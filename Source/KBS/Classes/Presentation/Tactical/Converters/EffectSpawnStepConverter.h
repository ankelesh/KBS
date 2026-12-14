#pragma once
#include "CoreMinimal.h"
#include "Presentation/PresentationBuildContext.h"

struct FTacLogEffectSpawnStep;
class UPresentationSequenceAction;

namespace TacticalLogConverters
{
	// Converts an effect spawn into a floating label with the effect's name, colored by polarity,
	// and the apply sound when the effect actually took hold.
	// Step.TargetUnitId must be present in Context.UnitLookup - an effect step referencing an
	// untracked unit is a broken log contract (unit is present in UnitLookup).
	void ConvertEffectSpawnStep(const FTacLogEffectSpawnStep& Step, const FPresentationBuildContext& Context,
	                           TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions);
}
