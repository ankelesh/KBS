#include "GameMechanics/Units/Components/AnimNotify_UnitSound.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameMechanics/Units/Components/UnitVisualsComponent.h"

float UAnimNotify_UnitSound::GetDefaultTriggerWeightThreshold_Implementation() const
{
	return 0.5f;
}

void UAnimNotify_UnitSound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	// The animation editor preview plays notifies on a mesh that belongs to no unit.
	const AActor* Owner = MeshComp->GetOwner();
	UUnitVisualsComponent* Visuals = Owner ? Owner->FindComponentByClass<UUnitVisualsComponent>() : nullptr;
	if (!Visuals)
	{
		return;
	}
	Visuals->PlaySound(MeshComp, SoundTag);
}
