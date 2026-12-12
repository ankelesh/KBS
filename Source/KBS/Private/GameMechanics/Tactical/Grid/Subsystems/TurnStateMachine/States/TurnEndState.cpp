#include "GameMechanics/Tactical/Grid/Subsystems/TurnStateMachine/States/TurnEndState.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TurnStateMachine/TacTurnOrder.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"

void FTurnEndState::Enter()
{
	if (AUnit* Unit = GetTurnOrder()->GetCurrentUnit())
	{
		UE_LOG(LogKBSTurn, Log, TEXT("Turn end:   %s"), *Unit->GetLogName());
		// A unit that waited is Queued again
		Unit->HandleTurnEnd(GetTurnOrder()->GetTurnState(Unit) != EUnitTurnState::Queued);
	}
	else
	{
		UE_LOG(LogKBSTurn, Log, TEXT("Turn end: acting unit is gone (died during its turn)"));
	}
	// Listeners see the unit's turn-end changes (flank tick, restored uses)
	BroadcastTurnEnd();
}

ETurnState FTurnEndState::NextState()
{
	if (GetTurnOrder()->IsRoundEnd())
	{
		return ETurnState::ERoundEndState;
	}
	else
	{
		return ETurnState::ETurnStartState;
	}
}
