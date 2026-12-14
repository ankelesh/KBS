#include "GameMechanics/Tactical/Grid/Subsystems/TurnStateMachine/States/ActionsProcessingState.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TurnStateMachine/TacTurnOrder.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Abilities/AbilityInventoryComponent.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacCombatSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacGridTargetingService.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacAbilityExecutorService.h"
#include "GameMechanics/Tactical/Grid/Components/GridHighlightComponent.h"
#include "GameplayTypes/TargetingDescriptor.h"
#include "GameplayTypes/AbilityTypesLibrary.h"
#include "GameplayTypes/AbilityTypes.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacAICombatService.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "GameMechanics/Units/Abilities/UnitAbilityDefinition.h"

void FActionsProcessingState::Enter()
{
	CheckAbilitiesAndSetupTurn();
}

void FActionsProcessingState::CellClicked(FTacCoordinates Cell)
{
	if (TurnProcessing == ETurnProcessingSubstate::EAwaitingInputState)
	{
		UE_LOG(LogKBSTurn, Log, TEXT("[Input] CellClicked [%d,%d]"), Cell.Row, Cell.Col);
		ExecuteAbilityOnTarget(Cell);
	}
	else
	{
		UE_LOG(LogKBSTurn, Verbose, TEXT("[Input] CellClicked [%d,%d] ignored (substate=%d)"), Cell.Row, Cell.Col,
		       static_cast<int32>(TurnProcessing));
	}
}

void FActionsProcessingState::AbilityClicked(UUnitAbility* Ability)
{
	checkf(Ability, TEXT("FActionsProcessingState::AbilityClicked - Ability is null"));

	if (TurnProcessing != ETurnProcessingSubstate::EAwaitingInputState)
	{
		UE_LOG(LogKBSTurn, Verbose, TEXT("[Input] AbilityClicked ignored (substate=%d)"),
		       static_cast<int32>(TurnProcessing));
		return;
	}

	AUnit* CurrentUnit = GetTurnOrder()->GetCurrentUnit();
	checkf(Ability->GetOwner() == CurrentUnit,
	       TEXT("FActionsProcessingState::AbilityClicked - ability does not belong to the acting unit"));

	UE_LOG(LogKBSTurn, Log, TEXT("[Input] AbilitySwitch -> %s"), *Ability->GetLogName());
	CurrentUnit->GetAbilityInventory()->EquipAbility(Ability);
	CheckAbilitiesAndSetupTurn();

	// Setup swaps an unavailable ability back out, so only fire if the clicked one stuck.
	if (TurnProcessing == ETurnProcessingSubstate::EAwaitingInputState
		&& CurrentUnit->GetAbilityInventory()->GetCurrentActiveAbility() == Ability
		&& Ability->IsSelfCast())
	{
		ExecuteAbilityOnTarget(CurrentUnit->GetGridMetadata().Coords);
	}
}

void FActionsProcessingState::ExecuteAbilityOnTarget(FTacCoordinates TargetCell)
{
	AUnit* CurrentUnit = GetTurnOrder()->GetCurrentUnit();
	UUnitAbility* Ability = CurrentUnit->GetAbilityInventory()->GetCurrentActiveAbility();

	UE_LOG(LogKBSTurn, Log, TEXT("[Input] Ability '%s' -> cell [%d,%d]"),
	       *Ability->GetLogName(), TargetCell.Row, TargetCell.Col);

	const FAbilityResult Result = GetExecutorService()->CheckAndExecute(Ability, TargetCell);

	// Rejected input leaves the substate untouched: a player keeps choosing, an AI turn is released.
	if (Result.bInvalidInput)
	{
		UE_LOG(LogKBSTurn, Warning, TEXT("[Input] Ability rejected target cell (bInvalidInput)"));
		if (!IsAIUnit(CurrentUnit))
		{
			ParentTurnSubsystem->OnTargetRejected.Broadcast();
		}
		return;
	}

	GetGridSubsystem()->ClearAllHighlights();

	// Nothing left to set up; the subsystem's win check takes over.
	if (Result.bBattleEnded)
	{
		TurnProcessing = ETurnProcessingSubstate::EFreeState;
		return;
	}

	TurnProcessing = ETurnProcessingSubstate::EAwaitingPresentationState;
	if (ParentTurnSubsystem->PresentPendingSlice())
	{
		UE_LOG(LogKBSTurn, Log, TEXT("Awaiting presentation"));
	}
	else
	{
		CheckAbilitiesAndSetupTurn();
	}
}

bool FActionsProcessingState::IsAIUnit(AUnit* Unit) const
{
	return !GetGridSubsystem()->GetPlayerTeam()->ContainsUnit(Unit);
}

UTacGridSubsystem* FActionsProcessingState::GetGridSubsystem() const
{
	return ParentTurnSubsystem->GetWorld()->GetSubsystem<UTacGridSubsystem>();
}

UTacAbilityExecutorService* FActionsProcessingState::GetExecutorService() const
{
	return ParentTurnSubsystem->GetWorld()->GetSubsystem<UTacCombatSubsystem>()->GetAbilityExecutorService();
}

void FActionsProcessingState::HandleAITurn(AUnit* Unit)
{
	UE_LOG(LogKBSTurn, Log, TEXT("AI turn for: %s"), *Unit->GetLogName());
	UTacAICombatService* AIService = ParentTurnSubsystem->GetAICombatService();
	FAiDecision Decision = AIService->ThinkOverNextAction(Unit);

	if (Decision.bHasDecision)
	{
		Unit->GetAbilityInventory()->EquipAbility(Decision.AbilityToUse);
		ExecuteAbilityOnTarget(Decision.TargetCell);
	}
	else
	{
		UE_LOG(LogKBSTurn, Warning, TEXT("AI has no decision for %s — ending turn"), *Unit->GetLogName());
	}
}

void FActionsProcessingState::CheckAbilitiesAndSetupTurn()
{
	// The turn is released unless a path below parks the state.
	TurnProcessing = ETurnProcessingSubstate::EFreeState;

	UTacGridSubsystem* GridSubsystem = GetGridSubsystem();
	GridSubsystem->ClearAllHighlights();

	AUnit* CurrentUnit = GetTurnOrder()->GetCurrentUnit();
	if (!CurrentUnit)
	{
		// The acting unit died during its own action (e.g. killed by a counter-attack); the turn order dropped it.
		UE_LOG(LogKBSTurn, Log, TEXT("Acting unit died during its action - turn ending"));
		return;
	}
	UAbilityInventoryComponent* Inventory = CurrentUnit->GetAbilityInventory();
	Inventory->RecheckContents();

	if (!Inventory->HasAnyAbilityAvailable())
	{
		UE_LOG(LogKBSTurn, Log, TEXT("No abilities available for %s — turn ending"), *CurrentUnit->GetLogName());
		return;
	}

	if (IsAIUnit(CurrentUnit))
	{
		HandleAITurn(CurrentUnit);
		return;
	}

	Inventory->EnsureValidAbility();
	UUnitAbility* CurrentAbility = Inventory->GetCurrentActiveAbility();

	UE_LOG(LogKBSTurn, Log, TEXT("Awaiting player input: %s | ability: %s"),
	       *CurrentUnit->GetLogName(), *CurrentAbility->GetLogName());

	UTacGridTargetingService* TargetingService = GridSubsystem->GetGridTargetingService();
	const FTargetingDescriptor AbilityTargeting = CurrentAbility->GetTargeting();
	SelectableCells = TargetingService->GetValidTargetCells(CurrentUnit, AbilityTargeting);
	const EHighlightType HighlightType = UAbilityTypesLibrary::TargetingToHighlightType(AbilityTargeting);

	GridSubsystem->ShowHighlights(SelectableCells, HighlightType);
	TurnProcessing = ETurnProcessingSubstate::EAwaitingInputState;
}

TArray<FTacCoordinates> FActionsProcessingState::GetSelectableCells() const
{
	return TurnProcessing == ETurnProcessingSubstate::EAwaitingInputState ? SelectableCells : TArray<FTacCoordinates>();
}

void FActionsProcessingState::OnPresentationComplete()
{
	if (TurnProcessing == ETurnProcessingSubstate::EAwaitingPresentationState)
	{
		UE_LOG(LogKBSTurn, Log, TEXT("Presentation complete, rechecking abilities"));
		CheckAbilitiesAndSetupTurn();
	}
}

ETurnState FActionsProcessingState::NextState()
{
	return ETurnState::ETurnEndState;
}
