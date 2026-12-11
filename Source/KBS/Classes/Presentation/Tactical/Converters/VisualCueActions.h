#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

class AUnit;
class UPresentationSequenceAction;

namespace TacticalLogConverters
{
	// The states that exclude State: its siblings under the same Visual.<Group> parent (Held.Bow vs Held.Sabre).
	// Checks that State is nested as Visual.<Group>.<State>.
	KBS_API FGameplayTagContainer SiblingStateTags(FGameplayTag State);

	// Appends the presentation of one gameplay cue (weapon/ability AnimTag) for a unit:
	//   - for every visual state the cue requires, a gated transition (e.g. draw the sabre, skipped if already held),
	//   - the cue montage itself, whose exit notify applies the cue's resulting state.
	// The actions carry tags only; montages and gating are resolved when each action executes.
	// Nothing is appended when the unit has neither a montage nor a reaction for the cue.
	void AppendVisualCueActions(AUnit* Unit, FGameplayTag Cue, FName ExitNotifyName,
	                            TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions);
}
