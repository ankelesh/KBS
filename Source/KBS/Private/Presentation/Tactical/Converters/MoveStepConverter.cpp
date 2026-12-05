#include "Presentation/Tactical/Converters/MoveStepConverter.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogAbilitySteps.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/UnitGridMetadata.h"
#include "GameMechanics/Units/Components/UnitVisualsComponent.h"
#include "Presentation/Tactical/Actions/TacticalMovePresentationAction.h"
#include "GameplayTypes/TacticalMovementConstants.h"

UMovePresentationAction* TacticalLogConverters::ConvertMoveStep(const FTacLogMoveStep& Step, const FPresentationBuildContext& Context)
{
	AUnit* const* FoundUnit = Context.UnitLookup->Find(Step.UnitId);
	checkf(FoundUnit, TEXT("Move step references unit %s - unit is present in UnitLookup"), *Step.UnitId.ToString());
	AUnit* Unit = *FoundUnit;

	const FVector Start = Context.GridSubsystem->GetCellWorldLocation(Step.FromCoords);
	const FVector End = Context.GridSubsystem->GetCellWorldLocation(Step.ToCoords);
	// Zero duration snaps to the destination on the first tick (teleport)
	const float Duration = Step.bIsAnimated ? FVector::Dist(Start, End) / Unit->GetMovementSpeed() : 0.f;
	FRotator TargetRotation = (End - Start).Rotation();
	TargetRotation.Yaw += FTacMovementConstants::ModelForwardOffset;

	UMovePresentationAction* Action = NewObject<UTacticalMovePresentationAction>();
	Action->Context.Actor = Unit;
	if (Step.bConcurrentWithNext)
	{
		Action->Context.TransitionPolicy = EPresentationTransitionPolicy::KeepForSequence;
	}
	Action->Context.Path.Add(FPresentationMoveSegment(Start, End, Duration, TargetRotation));

	// Same rule as UGridDataManager::PlaceUnit: flank cell faces the opposite flank, any other cell faces the enemy side
	const EUnitOrientation FinalOrientation = Step.ToCoords.IsFlankCell()
		? Step.ToCoords.GetFlankOrientation()
		: FUnitGridMetadata::DefaultOrientationForTeam(Unit->GetTeamSide());
	Action->Context.FinalRotation = UUnitVisualsComponent::OrientationToRotation(FinalOrientation);
	return Action;
}
