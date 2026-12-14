#include "Presentation/Tactical/Converters/StatusChangeStepConverter.h"
#include "Presentation/Tactical/TacticalPresentationBuilderConfig.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogAbilitySteps.h"
#include "GameMechanics/Units/Unit.h"
#include "Presentation/Tactical/Actions/FloatingTextPresentationAction.h"
#include "Presentation/Tactical/Converters/CombatSoundActions.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

void TacticalLogConverters::ConvertStatusChangeStep(const FTacLogStatusChangeStep& Step, const FPresentationBuildContext& Context,
                                                    TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions)
{
	AUnit* const* FoundUnit = Context.UnitLookup->Find(Step.UnitId);
	checkf(FoundUnit, TEXT("Status change step references unit %s - unit is present in UnitLookup"), *Step.UnitId.ToString());

	const FLinearColor ActiveColor   = Context.Config ? Context.Config->StatusActivatedColor   : FLinearColor::Yellow;
	const FLinearColor InactiveColor = Context.Config ? Context.Config->StatusDeactivatedColor : FLinearColor::Gray;

	UFloatingTextPresentationAction* Action = NewObject<UFloatingTextPresentationAction>();
	Action->Context.Actor = *FoundUnit;
	Action->Context.Text = StaticEnum<EUnitStatus>()->GetDisplayValueAsText(Step.Status);
	Action->Context.Color = Step.bActivated ? ActiveColor : InactiveColor;
	OutActions.Add(Action);

	if (Step.bActivated && Step.Status == EUnitStatus::Defending)
	{
		AppendCombatSound(*FoundUnit, TAG_AUDIO_COMBAT_DEFEND, Context, OutActions);
	}
}
