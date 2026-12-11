#include "Presentation/Tactical/Actions/TacticalMontagePresentationAction.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Components/UnitVisualsComponent.h"

AUnit& UTacticalMontagePresentationAction::GetUnit() const
{
	AUnit* Unit = Cast<AUnit>(Context.Actor);
	checkf(Unit, TEXT("UTacticalMontagePresentationAction: Actor must be an AUnit"));
	return *Unit;
}

void UTacticalMontagePresentationAction::OnExecute(EPlaybackMode PlaybackMode)
{
	AUnit& Unit = GetUnit();

	if (!Gate.SkipIfAllActive.IsEmpty() && Unit.GetVisualsComponent()->HasVisualTags(Gate.SkipIfAllActive))
	{
		FinishExecution(EVisualActionResult::Completed);
		return;
	}
	// Transition montages are optional: without one only the state changes
	if (!Unit.GetVisualsComponent()->HasMontage(Context.MontageTag))
	{
		ApplyExitState();
		FinishExecution(EVisualActionResult::Completed);
		return;
	}
	Super::OnExecute(PlaybackMode);
}

void UTacticalMontagePresentationAction::OnMontageExit(EVisualActionResult ExitResult)
{
	ApplyExitState();
}

void UTacticalMontagePresentationAction::ApplyExitState() const
{
	GetUnit().GetVisualsComponent()->ApplyVisualChange(Gate.OnExit);
}
