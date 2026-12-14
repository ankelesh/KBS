#include "Presentation/Tactical/Converters/UnitSpawnPayloadConverter.h"
#include "Presentation/Tactical/TacticalPresentationBuilderConfig.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogPayloads.h"
#include "GameMechanics/Units/Unit.h"
#include "Presentation/Tactical/Actions/FloatingTextPresentationAction.h"
#include "Presentation/Tactical/Converters/CombatSoundActions.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

void TacticalLogConverters::ConvertUnitSpawnPayload(const FUnitSpawnPayload& Payload, const FPresentationBuildContext& Context,
                                                    TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions)
{
	AUnit* const* FoundUnit = Context.UnitLookup->Find(Payload.SpawnedUnitId);
	checkf(FoundUnit, TEXT("Unit spawn payload references unit %s - unit is present in UnitLookup"), *Payload.SpawnedUnitId.ToString());

	const FLinearColor Color = Context.Config ? Context.Config->UnitSpawnedColor : FLinearColor::White;

	UFloatingTextPresentationAction* Action = NewObject<UFloatingTextPresentationAction>();
	Action->Context.Actor = *FoundUnit;
	Action->Context.Text = NSLOCTEXT("UnitSpawnPayloadConverter", "Spawned", "Spawned");
	Action->Context.Color = Color;
	OutActions.Add(Action);

	if (Payload.bIsSummon)
	{
		AppendCombatSound(*FoundUnit, TAG_AUDIO_COMBAT_SUMMON, Context, OutActions);
	}
}
