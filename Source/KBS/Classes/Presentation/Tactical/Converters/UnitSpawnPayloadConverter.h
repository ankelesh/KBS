#pragma once
#include "CoreMinimal.h"
#include "Presentation/PresentationBuildContext.h"

struct FUnitSpawnPayload;
class UPresentationSequenceAction;

namespace TacticalLogConverters
{
	// Converts a unit spawn into a floating "Spawned" label, plus the summon sound for a summon.
	// Payload.SpawnedUnitId must be present in Context.UnitLookup - a spawn payload referencing
	// an untracked unit is a broken log contract (unit is present in UnitLookup).
	void ConvertUnitSpawnPayload(const FUnitSpawnPayload& Payload, const FPresentationBuildContext& Context,
	                            TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions);
}
