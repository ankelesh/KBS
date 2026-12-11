#include "GameMechanics/Units/Abilities/Defaults/MovementAbility.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacLogSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogAbilitySteps.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogPayloads.h"
#include "GameMechanics/Units/Abilities/Defaults/MovementAbilityDefinition.h"
#include "GameMechanics/Units/Unit.h"
#include "GameplayTypes/Tags/Tactical/AbilityTags.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacGridMovementService.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacGridTargetingService.h"
#include "GameplayTypes/GridCoordinates.h"

FTargetingDescriptor UMovementAbility::GetTargeting() const
{
	const UMovementAbilityDefinition* MoveDef = CastChecked<UMovementAbilityDefinition>(Config);
	checkf(Owner, TEXT("UMovementAbility::GetTargeting called without an owner"));
	return Owner->GetGridMetadata().Coords.Layer == ETacGridLayer::Air
		? MoveDef->AirTargeting
		: MoveDef->GroundTargeting;
}

FAbilityExecutionResult UMovementAbility::Execute(FTacCoordinates TargetCell)
{
	check(Owner);
	UTacGridMovementService* MovementService = GetMovementService();
	UTacLogSubsystem* LogSubsystem = GetLogSubsystem();
	check(MovementService);
	check(LogSubsystem);

	const UMovementAbilityDefinition* MoveDef = CastChecked<UMovementAbilityDefinition>(Config);
	const FTacCoordinates FromCoords = Owner->GetGridMetadata().Coords;
	// Read before moving: targeting depends on the layer the owner is on
	const EMovementPattern Pattern = GetTargeting().MovementPattern;

	FGuid EventId = LogSubsystem->OpenEvent(ETacLogEventType::Ability, ETacLogEventOrigin::Initiated,
	                                        Owner->GetUnitID(), FGuid());

	AUnit* SwappedUnit = nullptr;
	const bool bSuccess = MoveDef->bIsAnimated
		? MovementService->MoveUnit(Owner, TargetCell, Pattern, &SwappedUnit)
		: MovementService->TeleportUnit(Owner, TargetCell);
	check(bSuccess);

	// May differ from TargetCell: multi-cell movers resolve the clicked cell to their new primary cell
	const FTacCoordinates ToCoords = Owner->GetGridMetadata().Coords;

	FAbilityUsePayload Payload;
	Payload.AbilityAssetId    = Config->GetPrimaryAssetId();
	Payload.AbilityInstanceId = AbilityId;
	Payload.Command           = TargetCell;
	if (SwappedUnit)
	{
		Payload.Steps.Add(TInstancedStruct<FTacLogStepBase>::Make<FTacLogMoveStep>(
			FTacLogMoveStep::Make(SwappedUnit->GetUnitID(), ToCoords, FromCoords,
			                      MoveDef->bIsAnimated, /*bConcurrentWithNext=*/true)));
	}
	Payload.Steps.Add(TInstancedStruct<FTacLogStepBase>::Make<FTacLogMoveStep>(
		FTacLogMoveStep::Make(Owner->GetUnitID(), FromCoords, ToCoords, MoveDef->bIsAnimated)));
	LogSubsystem->CloseEvent(EventId, TInstancedStruct<FTacLogPayload>::Make<FAbilityUsePayload>(MoveTemp(Payload)));

	ConsumeUse();
	SetCompletionTag();
	return FAbilityExecutionResult::MakeOk(DecideTurnRelease());
}

bool UMovementAbility::CanExecute(FTacCoordinates TargetCell) const
{
	check(Owner);
	if (RemainingUses <= 0) return false;
	if (!CanActByContext()) return false;
	if (!Owner->GetStats().Status.CanMove() || !PassesFlankGate()) return false;
	UTacGridTargetingService* TargetingService = GetTargetingService();
	check(TargetingService);
	return TargetingService->HasValidTargetAtCell(Owner, TargetCell, GetTargeting());
}

bool UMovementAbility::CanExecute() const
{
	check(Owner);
	if (!RemainingUses) return false;
	if (!CanActByContext()) return false;
	if (!Owner->GetStats().Status.CanMove() || !PassesFlankGate()) return false;
	UTacGridTargetingService* TargetingService = GetTargetingService();
	check(TargetingService);
	return TargetingService->HasAnyValidTargets(Owner, GetTargeting());
}

FGameplayTagContainer UMovementAbility::BuildTags() const
{
	FGameplayTagContainer Tags = Super::BuildTags();
	Tags.AddTag(TAG_ABILITY_MOVEMENT);
	return Tags;
}


