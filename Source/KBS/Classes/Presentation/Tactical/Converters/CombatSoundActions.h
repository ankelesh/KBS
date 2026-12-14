#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class AUnit;
class USoundBase;
class UPresentationSequenceAction;
struct FPresentationBuildContext;

namespace TacticalLogConverters
{
	// A generic sound from the builder config's combat set (Audio.Combat.*). Null means silence.
	USoundBase* FindCombatSound(const FPresentationBuildContext& Context, FGameplayTag Tag);

	// Appends a world sound at the unit; nothing when Sound is null.
	void AppendSoundAction(AUnit* Actor, USoundBase* Sound, TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions);

	void AppendCombatSound(AUnit* Actor, FGameplayTag Tag, const FPresentationBuildContext& Context,
	                       TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions);
}
