#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "AnimNotify_UnitSound.generated.h"

// Marks the frame where the unit plays SoundTag; the unit's visuals pick the sound.
UCLASS(meta = (DisplayName = "KBS Unit Sound"))
class KBS_API UAnimNotify_UnitSound : public UAnimNotify
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	FGameplayTag SoundTag;

	virtual float GetDefaultTriggerWeightThreshold_Implementation() const override;
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
};
