#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "GameplayTagContainer.h"
#include "AnimNotify_KbsUnitSound.generated.h"

UCLASS(meta = (DisplayName = "KBS Unit Sound"))
class KBS_API UAnimNotify_KbsUnitSound : public UAnimNotify
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	FGameplayTag SoundTag;

	virtual float GetDefaultTriggerWeightThreshold_Implementation() const override;
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;
};
