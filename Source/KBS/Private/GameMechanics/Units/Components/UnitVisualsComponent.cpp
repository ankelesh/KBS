#include "GameMechanics/Units/Components/UnitVisualsComponent.h"
#include "GameMechanics/Units/Components/Config/UnitVisualDefinition.h"
#include "GameMechanics/Units/Components/Config/UnitRigDefinition.h"
#include "GameMechanics/Units/Components/UnitAnimInstance.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Components/Config/UnitCueReaction.h"
#include "Audio/KbsAudioSubsystem.h"
#include "Audio/KbsSoundSet.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameplayTypes/CollisionChannels.h"
UUnitVisualsComponent::UUnitVisualsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetMobility(EComponentMobility::Movable);
}

void UUnitVisualsComponent::BeginPlay()
{
	Super::BeginPlay();
	AUnit* OwnerUnit = Cast<AUnit>(GetOwner());
	checkf(OwnerUnit, TEXT("UUnitVisualsComponent must be owned by AUnit"));
	OwnerUnit->OnOrientationChanged.AddUObject(this, &UUnitVisualsComponent::OnOwnerOrientationChanged);
	OwnerUnit->OnUnitFieldPresenceChange.AddDynamic(this, &UUnitVisualsComponent::OnOwnerFieldPresenceChanged);
}

void UUnitVisualsComponent::OnOwnerOrientationChanged(EUnitOrientation NewOrientation)
{
	GetOwner()->SetActorRotation(OrientationToRotation(NewOrientation));
	if (VisualsRoot)
	{
		// For 2-cell units the model center sits between primary and extra cell.
		// Extra cell is always at local (0, -CellSize, 0), so shift by half that.
		const FVector Offset = CachedUnitSize > 1
			? FVector(0.0f, -CachedCellSize * 0.5f, 0.0f)
			: FVector::ZeroVector;
		VisualsRoot->SetRelativeLocation(Offset);
	}
}

FRotator UUnitVisualsComponent::OrientationToRotation(EUnitOrientation Orientation)
{
	switch (Orientation)
	{
	case EUnitOrientation::GridBottom: return FRotator(0.0f,   0.0f, 0.0f);
	case EUnitOrientation::GridTop:    return FRotator(0.0f, 180.0f, 0.0f);
	case EUnitOrientation::GridRight:  return FRotator(0.0f, -90.0f, 0.0f);
	case EUnitOrientation::GridLeft:   return FRotator(0.0f,  90.0f, 0.0f);
	}
	return FRotator::ZeroRotator;
}

void UUnitVisualsComponent::ReverseExtraCellOffset()
{
	if (VisualsRoot && CachedUnitSize > 1)
		VisualsRoot->SetRelativeLocation(FVector(0.f, CachedCellSize * 0.5f, 0.f));
}

void UUnitVisualsComponent::OnOwnerFieldPresenceChanged(AUnit* Unit, bool bIsOnField)
{
	VisualsRoot->SetVisibility(bIsOnField, true);
	RefreshMeshVisibility();
}

void UUnitVisualsComponent::ClearAllMeshComponents()
{
	for (int32 i = SpawnedMeshComponents.Num() - 1; i >= 0; --i)
	{
		if (SpawnedMeshComponents[i])
		{
			SpawnedMeshComponents[i]->DestroyComponent();
		}
	}
	SpawnedMeshComponents.Empty();
	for (int32 i = Rigs.Num() - 1; i >= 0; --i)
	{
		Rigs[i].RigRoot->DestroyComponent();
	}
	Rigs.Empty();
	AnchorRigIndex = INDEX_NONE;
	VisualTags.Reset();
}
void UUnitVisualsComponent::SwapVisualDefinition(UUnitVisualDefinition* NewDefinition)
{
	ClearAllMeshComponents();
	InitializeFromDefinition(NewDefinition);
}

void UUnitVisualsComponent::InitializeFromDefinition(UUnitVisualDefinition* Definition)
{
	checkf(Definition, TEXT("UUnitVisualsComponent: '%s' initialized with null UnitVisualDefinition"), *GetOwner()->GetName());
	checkf(!Definition->Rigs.IsEmpty(), TEXT("UUnitVisualsComponent: '%s' has no rigs"), *Definition->GetName());
	VisualDefinition = Definition;
	if (!VisualsRoot)
	{
		VisualsRoot = NewObject<USceneComponent>(GetOwner(), USceneComponent::StaticClass(), TEXT("VisualsRoot"));
		VisualsRoot->SetupAttachment(this);
		VisualsRoot->SetMobility(EComponentMobility::Movable);
		VisualsRoot->RegisterComponent();
	}

	VisualTags = Definition->DefaultVisualTags;

	TArray<const FUnitRigSlot*> Pending;
	for (const FUnitRigSlot& Slot : Definition->Rigs)
	{
		Pending.Add(&Slot);
	}
	while (!Pending.IsEmpty())
	{
		const int32 PendingBefore = Pending.Num();
		for (int32 i = 0; i < Pending.Num();)
		{
			const FUnitRigSlot& Slot = *Pending[i];
			if (Slot.ParentRigId.IsNone())
			{
				BuildRig(Slot, nullptr);
			}
			else if (const FUnitRigInstance* Parent = Rigs.FindByPredicate(
				[&Slot](const FUnitRigInstance& Rig) { return Rig.RigId == Slot.ParentRigId; }))
			{
				BuildRig(Slot, Parent->PrimaryMesh);
			}
			else
			{
				++i;
				continue;
			}
			Pending.RemoveAt(i);
		}
		checkf(Pending.Num() < PendingBefore, TEXT("UUnitVisualsComponent: '%s' has missing or cyclic rig parents"), *Definition->GetName());
	}

	AnchorRigIndex = Rigs.IndexOfByPredicate(
		[Definition](const FUnitRigInstance& Rig) { return Rig.RigId == Definition->AnchorRigId; });
	checkf(AnchorRigIndex != INDEX_NONE, TEXT("UUnitVisualsComponent: '%s' anchor rig '%s' not found"),
		*Definition->GetName(), *Definition->AnchorRigId.ToString());
	RefreshMeshVisibility();
}

void UUnitVisualsComponent::BuildRig(const FUnitRigSlot& Slot, USkeletalMeshComponent* ParentMesh)
{
	const UUnitRigDefinition* RigDefinition = Slot.Rig;
	checkf(RigDefinition, TEXT("UUnitVisualsComponent: rig slot '%s' has no Rig"), *Slot.RigId.ToString());

	FUnitRigInstance& Rig = Rigs.AddDefaulted_GetRef();
	Rig.RigId = Slot.RigId;
	Rig.Definition = RigDefinition;

	Rig.RigRoot = NewObject<USceneComponent>(GetOwner(), USceneComponent::StaticClass(),
		MakeUniqueObjectName(GetOwner(), USceneComponent::StaticClass(), *FString::Printf(TEXT("Rig_%s"), *Slot.RigId.ToString())));
	Rig.RigRoot->SetMobility(EComponentMobility::Movable);
	if (ParentMesh)
	{
		checkf(Slot.ParentSocket.IsNone() || ParentMesh->DoesSocketExist(Slot.ParentSocket),
			TEXT("UUnitVisualsComponent: rig '%s' parent socket '%s' missing"), *Slot.RigId.ToString(), *Slot.ParentSocket.ToString());
		Rig.RigRoot->SetupAttachment(ParentMesh, Slot.ParentSocket);
	}
	else
	{
		Rig.RigRoot->SetupAttachment(VisualsRoot);
	}
	Rig.RigRoot->SetRelativeTransform(Slot.RelativeTransform);
	Rig.RigRoot->RegisterComponent();

	// Primary first: followers and socket-attached meshes need it
	const FUnitMeshDescriptor* PrimaryDescriptor = RigDefinition->Meshes.FindByPredicate(
		[](const FUnitMeshDescriptor& Descriptor) { return Descriptor.bIsPrimaryMesh; });
	checkf(PrimaryDescriptor, TEXT("UUnitVisualsComponent: rig '%s' has no primary mesh"), *RigDefinition->GetName());
	Rig.PrimaryMesh = CastChecked<USkeletalMeshComponent>(CreateMeshComponent(*PrimaryDescriptor, Rig.RigRoot, nullptr));
	Rig.PrimaryMesh->SetAnimInstanceClass(RigDefinition->AnimationClass);
	Rig.PrimaryMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	Rig.PrimaryMesh->InitAnim(true);
	if (ParentMesh)
	{
		Rig.PrimaryMesh->AddTickPrerequisiteComponent(ParentMesh);
	}

	for (const FUnitMeshDescriptor& Descriptor : RigDefinition->Meshes)
	{
		if (&Descriptor == PrimaryDescriptor)
		{
			continue;
		}
		UMeshComponent* Mesh = CreateMeshComponent(Descriptor, Rig.RigRoot, Rig.PrimaryMesh);
		if (!Descriptor.VisibleWhen.IsEmpty())
		{
			Rig.ConditionalMeshes.Add({Mesh, Descriptor.VisibleWhen});
		}
		if (USkeletalMeshComponent* Follower = Cast<USkeletalMeshComponent>(Mesh))
		{
			Follower->SetLeaderPoseComponent(Rig.PrimaryMesh);
#if WITH_EDITOR
			Follower->TickAnimation(0.0f, false);
#endif
		}
	}
}

UMeshComponent* UUnitVisualsComponent::CreateMeshComponent(const FUnitMeshDescriptor& Descriptor, USceneComponent* RigRoot,
	USkeletalMeshComponent* RigPrimaryMesh)
{
	UMeshComponent* NewMeshComponent = nullptr;
	if (Descriptor.MeshType == EUnitMeshType::Skeletal)
	{
		USkeletalMesh* LoadedMesh = Descriptor.SkeletalMesh.LoadSynchronous();
		checkf(LoadedMesh, TEXT("UUnitVisualsComponent: skeletal mesh '%s' failed to load"), *Descriptor.SkeletalMesh.ToString());
		USkeletalMeshComponent* SkelMeshComp = NewObject<USkeletalMeshComponent>(GetOwner(), USkeletalMeshComponent::StaticClass(),
			MakeUniqueObjectName(GetOwner(), USkeletalMeshComponent::StaticClass(), TEXT("SkeletalMesh")));
		SkelMeshComp->SetSkeletalMesh(LoadedMesh);
		SkelMeshComp->SetComponentTickEnabled(true);
		SkelMeshComp->PrimaryComponentTick.bCanEverTick = true;
#if WITH_EDITOR
		SkelMeshComp->SetUpdateAnimationInEditor(true);
#endif
		NewMeshComponent = SkelMeshComp;
	}
	else
	{
		UStaticMesh* LoadedMesh = Descriptor.StaticMesh.LoadSynchronous();
		checkf(LoadedMesh, TEXT("UUnitVisualsComponent: static mesh '%s' failed to load"), *Descriptor.StaticMesh.ToString());
		UStaticMeshComponent* StaticMeshComp = NewObject<UStaticMeshComponent>(GetOwner(), UStaticMeshComponent::StaticClass(),
			MakeUniqueObjectName(GetOwner(), UStaticMeshComponent::StaticClass(), TEXT("StaticMesh")));
		StaticMeshComp->SetStaticMesh(LoadedMesh);
		NewMeshComponent = StaticMeshComp;
	}
	NewMeshComponent->SetMobility(EComponentMobility::Movable);

	const bool bOnPrimarySocket = !Descriptor.ParentSocket.IsNone() && RigPrimaryMesh;
	NewMeshComponent->AttachToComponent(bOnPrimarySocket ? static_cast<USceneComponent*>(RigPrimaryMesh) : RigRoot,
		FAttachmentTransformRules::KeepRelativeTransform, bOnPrimarySocket ? Descriptor.ParentSocket : NAME_None);
	NewMeshComponent->SetRelativeTransform(Descriptor.RelativeTransform);
	NewMeshComponent->RegisterComponent();
	SpawnedMeshComponents.Add(NewMeshComponent);

	SetupCollisionForMesh(NewMeshComponent);
	for (int32 i = 0; i < Descriptor.MaterialOverrides.Num(); ++i)
	{
		if (UMaterialInterface* Material = Descriptor.MaterialOverrides[i].LoadSynchronous())
		{
			NewMeshComponent->SetMaterial(i, Material);
		}
	}
	return NewMeshComponent;
}
void UUnitVisualsComponent::SetupCollisionForMesh(UPrimitiveComponent* MeshComponent)
{
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	MeshComponent->SetCollisionResponseToChannel(ECC_TacPick, ECR_Overlap);
}

const FUnitRigInstance& UUnitVisualsComponent::GetAnchorRig() const
{
	checkf(Rigs.IsValidIndex(AnchorRigIndex), TEXT("UUnitVisualsComponent: %s has no anchor rig"), *GetOwner()->GetName());
	return Rigs[AnchorRigIndex];
}

FVector UUnitVisualsComponent::GetAnchorSocketLocation(FName SocketName) const
{
	const USkeletalMeshComponent* AnchorMesh = GetAnchorRig().PrimaryMesh;
	checkf(AnchorMesh->DoesSocketExist(SocketName), TEXT("UUnitVisualsComponent: socket '%s' missing on anchor rig of %s"),
		*SocketName.ToString(), *GetOwner()->GetName());
	return AnchorMesh->GetSocketLocation(SocketName);
}

namespace
{
	UAnimMontage* FindMontage(const UUnitAnimationSet* AnimationSet, FGameplayTag Tag, bool bAllowParentFallback)
	{
		if (!AnimationSet)
		{
			return nullptr;
		}
		for (FGameplayTag Current = Tag; Current.IsValid(); Current = bAllowParentFallback ? Current.RequestDirectParent() : FGameplayTag())
		{
			if (const TObjectPtr<UAnimMontage>* Found = AnimationSet->Montages.Find(Current))
			{
				return Found->Get();
			}
		}
		return nullptr;
	}
}

bool UUnitVisualsComponent::HasMontage(FGameplayTag Tag) const
{
	if (!Tag.IsValid())
	{
		return false;
	}
	for (int32 Index = 0; Index < Rigs.Num(); ++Index)
	{
		if (FindMontage(Rigs[Index].Definition->AnimationSet, Tag, Index == AnchorRigIndex))
		{
			return true;
		}
	}
	return false;
}

TArray<FMontageTarget> UUnitVisualsComponent::ResolveMontages(FGameplayTag Tag) const
{
	TArray<FMontageTarget> Matches;
	if (!Tag.IsValid())
	{
		return Matches;
	}
	for (int32 Index = 0; Index < Rigs.Num(); ++Index)
	{
		const FUnitRigInstance& Rig = Rigs[Index];
		UAnimMontage* Montage = FindMontage(Rig.Definition->AnimationSet, Tag, Index == AnchorRigIndex);
		if (!Montage)
		{
			continue;
		}
		const bool bAnchor = Index == AnchorRigIndex;
		const FMontageTarget Match{Rig.PrimaryMesh->GetAnimInstance(), Montage, bAnchor};
		if (bAnchor)
		{
			Matches.Insert(Match, 0);
		}
		else
		{
			Matches.Add(Match);
		}
	}
	return Matches;
}

bool UUnitVisualsComponent::ChangeVisualTag(FGameplayTag Tag, bool bActive)
{
	checkf(Tag.IsValid(), TEXT("UUnitVisualsComponent: invalid visual tag"));
	if (VisualTags.HasTagExact(Tag) == bActive)
	{
		return false;
	}
	if (bActive)
	{
		VisualTags.AddTag(Tag);
	}
	else
	{
		VisualTags.RemoveTag(Tag);
	}
	return true;
}

void UUnitVisualsComponent::SetVisualTag(FGameplayTag Tag, bool bActive)
{
	if (ChangeVisualTag(Tag, bActive))
	{
		RefreshMeshVisibility();
	}
}

void UUnitVisualsComponent::ApplyVisualChange(const FVisualStateChange& Change)
{
	bool bChanged = false;
	for (const FGameplayTag& Tag : Change.Remove)
	{
		bChanged |= ChangeVisualTag(Tag, false);
	}
	for (const FGameplayTag& Tag : Change.Add)
	{
		bChanged |= ChangeVisualTag(Tag, true);
	}
	if (bChanged)
	{
		RefreshMeshVisibility();
	}
}

void UUnitVisualsComponent::RefreshMeshVisibility()
{
	// A hidden root means the unit is off the field: its meshes must stay hidden whatever the state says
	if (!VisualsRoot->IsVisible())
	{
		return;
	}
	for (const FUnitRigInstance& Rig : Rigs)
	{
		for (const FConditionalMesh& Conditional : Rig.ConditionalMeshes)
		{
			// A hidden mesh must not keep blocking visibility traces or picks
			const bool bShown = VisualTags.HasAll(Conditional.VisibleWhen);
			Conditional.Mesh->SetVisibility(bShown, true);
			Conditional.Mesh->SetCollisionEnabled(bShown ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		}
	}
}

FUnitCueReaction UUnitVisualsComponent::ResolveCue(FGameplayTag Cue) const
{
	TArray<const UUnitRigDefinition*, TInlineAllocator<4>> RigDefs;
	for (const FUnitRigInstance& Rig : Rigs)
	{
		RigDefs.Add(Rig.Definition);
	}
	return UnitCue::Merge(RigDefs, Cue);
}

FGameplayTag UUnitVisualsComponent::ResolveTransition(FGameplayTag State) const
{
	for (const FUnitRigInstance& Rig : Rigs)
	{
		if (const FGameplayTag* Transition = Rig.Definition->StateTransitions.Find(State))
		{
			return *Transition;
		}
	}
	return FGameplayTag();
}

void UUnitVisualsComponent::PlaySound(const USkeletalMeshComponent* FiringMesh, FGameplayTag Tag) const
{
	checkf(FiringMesh, TEXT("UUnitVisualsComponent::PlaySound requires the firing mesh"));
	const FUnitRigInstance* FiringRig = Rigs.FindByPredicate(
		[FiringMesh](const FUnitRigInstance& Rig) { return Rig.PrimaryMesh == FiringMesh; });
	checkf(FiringRig, TEXT("UUnitVisualsComponent::PlaySound: mesh '%s' is not a rig primary mesh"), *FiringMesh->GetName());

	UKbsAudioSubsystem* Audio = GetWorld()->GetGameInstance()->GetSubsystem<UKbsAudioSubsystem>();

	TArray<const UKbsSoundSet*, TInlineAllocator<3>> Chain;
	if (FiringRig->Definition->Sounds)
	{
		Chain.Add(FiringRig->Definition->Sounds);
	}
	if (VisualDefinition->Sounds)
	{
		Chain.Add(VisualDefinition->Sounds);
	}
	Chain.Add(&Audio->GetDefaultUnitSounds());
	if (USoundBase* Sound = Audio->FindSound(Chain, Tag))
	{
		UGameplayStatics::SpawnSoundAtLocation(GetWorld(), Sound, FiringMesh->GetComponentLocation());
	}
}

void UUnitVisualsComponent::SetIsDead(bool bDead)
{
	for (const FUnitRigInstance& Rig : Rigs)
	{
		UUnitAnimInstance* AnimInstance = Cast<UUnitAnimInstance>(Rig.PrimaryMesh->GetAnimInstance());
		checkf(AnimInstance, TEXT("UUnitVisualsComponent::SetIsDead: rig '%s' AnimBP must be parented to UUnitAnimInstance"), *Rig.RigId.ToString());
		AnimInstance->SetIsDead(bDead);
	}
}

void UUnitVisualsComponent::SetIsMoving(bool bMoving)
{
	for (const FUnitRigInstance& Rig : Rigs)
	{
		UUnitAnimInstance* AnimInstance = Cast<UUnitAnimInstance>(Rig.PrimaryMesh->GetAnimInstance());
		checkf(AnimInstance, TEXT("UUnitVisualsComponent::SetIsMoving: rig '%s' AnimBP must be parented to UUnitAnimInstance"), *Rig.RigId.ToString());
		AnimInstance->SetIsMoving(bMoving);
	}
}
