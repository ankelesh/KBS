#pragma once
#include "CoreMinimal.h"
#include "Presentation/PresentationBuildContext.h"

struct FTacEffectPayload;
class UPresentationSequenceAction;

namespace TacticalLogConverters
{
	// Converts an effect-trigger event into its Niagara VFX and, for a damage tick, its tick sound.
	// Payload.OwnerUnitId must be present in Context.UnitLookup - an effect payload referencing
	// an untracked unit is a broken log contract (unit is present in UnitLookup).
	void ConvertTacEffectPayload(const FTacEffectPayload& Payload, const FPresentationBuildContext& Context,
	                             TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions);
}
