#pragma once
#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "GameplayTypes/GridCoordinates.h"
#include "GameplayTagContainer.h"
#include "GameplayTypes/MontageSource.h"
#include "GameMechanics/Units/Components/Config/UnitCueReaction.h"
#include "UnitVisualsComponent.generated.h"
class UUnitVisualDefinition;
struct FUnitRigSlot;
struct FUnitMeshDescriptor;
class UUnitRigDefinition;
class UUnitAnimationSet;
class USkeletalMeshComponent;
class UStaticMesh;
class UMeshComponent;
class UPrimitiveComponent;
class UAnimMontage;
class UAnimInstance;
class UBattleEffect;
class USoundBase;
class UKbsSoundSet;

USTRUCT()
struct FConditionalMesh
{
	GENERATED_BODY()
	UPROPERTY()
	TObjectPtr<UMeshComponent> Mesh;
	UPROPERTY()
	FGameplayTagContainer VisibleWhen;
};

// Runtime state of one placed rig. Its meshes are owned by UUnitVisualsComponent::SpawnedMeshComponents.
USTRUCT()
struct FUnitRigInstance
{
	GENERATED_BODY()
	FName RigId = NAME_None;
	UPROPERTY()
	TObjectPtr<USceneComponent> RigRoot;
	UPROPERTY()
	TObjectPtr<USkeletalMeshComponent> PrimaryMesh;
	UPROPERTY()
	TObjectPtr<const UUnitRigDefinition> Definition;
	// Meshes whose visibility follows the unit's visual state tags
	UPROPERTY()
	TArray<FConditionalMesh> ConditionalMeshes;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class KBS_API UUnitVisualsComponent : public USceneComponent, public IMontageSource
{
	GENERATED_BODY()
public:
	UUnitVisualsComponent();
	virtual void BeginPlay() override;
	void InitializeFromDefinition(UUnitVisualDefinition* Definition);
	void SwapVisualDefinition(UUnitVisualDefinition* NewDefinition);
	void SetUnitSize(int32 InUnitSize) { CachedUnitSize = InUnitSize; }
	void ClearAllMeshComponents();
	const TArray<TObjectPtr<USceneComponent>>& GetAllMeshComponents() const { return SpawnedMeshComponents; }
	void SetCellSize(float InCellSize) { CachedCellSize = InCellSize; }
	void ReverseExtraCellOffset();
	FVector GetAnchorSocketLocation(FName SocketName) const;
	// Per-rig montage match by tag. The anchor falls back to parent tags (Animation.Attack.Slash -> Animation.Attack);
	// other rigs play only an exact match, so a mount does not react to every attack variant.
	// The anchor's match, when there is one, comes first and is the only one flagged bDrives: presentation waits on it.
	// Companion (non-anchor) montages are fire-and-forget: nothing stops them, so a skip or a following move can overlap them.
	virtual TArray<FMontageTarget> ResolveMontages(FGameplayTag Tag) const override;
	// Same lookup as ResolveMontages without building the list
	bool HasMontage(FGameplayTag Tag) const;
	// Unit-wide presentation state. Never read by gameplay.
	void SetVisualTag(FGameplayTag Tag, bool bActive);
	// Remove first, then add; refreshes mesh visibility once
	void ApplyVisualChange(const FVisualStateChange& Change);
	bool HasVisualTags(const FGameplayTagContainer& Tags) const { return VisualTags.HasAll(Tags); }
	// Data only: all rigs' reactions for the cue merged (requirements and results are unions). Empty when no rig reacts.
	FUnitCueReaction ResolveCue(FGameplayTag Cue) const;
	// Montage tag for switching to State, from the rigs' StateTransitions; invalid when no rig defines one.
	FGameplayTag ResolveTransition(FGameplayTag State) const;
	// Plays the sound selected by the firing rig, then the visual definition, then the default unit set, at the firing mesh.
	// Silent when no set has a sound for the tag.
	void PlaySound(const USkeletalMeshComponent* FiringMesh, FGameplayTag Tag) const;
	void SetIsDead(bool bDead);
	void SetIsMoving(bool bMoving);
	static FRotator OrientationToRotation(EUnitOrientation Orientation);
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> VisualsRoot;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<TObjectPtr<USceneComponent>> SpawnedMeshComponents;
private:
	// ParentMesh is the parent rig's primary mesh, nullptr for a root slot
	void BuildRig(const FUnitRigSlot& Slot, USkeletalMeshComponent* ParentMesh);
	UMeshComponent* CreateMeshComponent(const FUnitMeshDescriptor& Descriptor, USceneComponent* RigRoot, USkeletalMeshComponent* RigPrimaryMesh);
	const FUnitRigInstance& GetAnchorRig() const;
	void RefreshMeshVisibility();
	void SetupCollisionForMesh(UPrimitiveComponent* MeshComponent);
	bool ChangeVisualTag(FGameplayTag Tag, bool bActive);
	UFUNCTION() void OnOwnerFieldPresenceChanged(AUnit* Unit, bool bIsOnField);
	void OnOwnerOrientationChanged(EUnitOrientation NewOrientation);

	// Parents before children
	UPROPERTY()
	TArray<FUnitRigInstance> Rigs;
	UPROPERTY()
	TObjectPtr<UUnitVisualDefinition> VisualDefinition;
	int32 AnchorRigIndex = INDEX_NONE;
	FGameplayTagContainer VisualTags;

	int32 CachedUnitSize = 1;
	float CachedCellSize = 200.0f;
};
