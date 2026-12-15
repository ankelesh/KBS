#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class AUnit;
class USoundBase;
class UPresentationSequenceAction;
struct FPresentationBuildContext;
struct FTacLogHitRecord;

namespace TacticalLogConverters
{
	// Which sound a hit's outcome plays on its target. Impact is a plain landed hit that took health.
	enum class EHitSoundKind : uint8
	{
		None,
		Miss,
		Impact,
		Heal,
		Ward,
		Immune
	};

	KBS_API EHitSoundKind ClassifyHitSound(const FTacLogHitRecord& Hit);

	// A generic sound from the builder config's combat set (Audio.Combat.*). Null means silence.
	USoundBase* FindCombatSound(const FPresentationBuildContext& Context, FGameplayTag Tag);

	// Appends a world sound at the unit; nothing when Sound is null.
	void AppendSoundAction(AUnit* Actor, USoundBase* Sound, TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions);

	void AppendCombatSound(AUnit* Actor, FGameplayTag Tag, const FPresentationBuildContext& Context,
	                       TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions);
}
