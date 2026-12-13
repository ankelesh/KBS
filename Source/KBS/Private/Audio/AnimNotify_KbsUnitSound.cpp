#include "Audio/AnimNotify_KbsUnitSound.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameMechanics/Units/Components/UnitVisualsComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

float UAnimNotify_KbsUnitSound::GetDefaultTriggerWeightThreshold_Implementation() const
{
	return 0.5f;
}

void UAnimNotify_KbsUnitSound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	if (!MeshComp || !MeshComp->GetOwner() || !MeshComp->GetWorld() || !MeshComp->GetWorld()->GetGameInstance())
	{
		return;
	}
	UUnitVisualsComponent* Visuals = MeshComp->GetOwner()->FindComponentByClass<UUnitVisualsComponent>();
	if (!Visuals)
	{
		return;
	}
	if (USoundBase* Sound = Visuals->ResolveSound(MeshComp, SoundTag))
	{
		UGameplayStatics::SpawnSoundAtLocation(MeshComp->GetWorld(), Sound, MeshComp->GetComponentLocation());
	}
}
