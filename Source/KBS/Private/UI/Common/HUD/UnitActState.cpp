#include "UI/Common/HUD/UnitActState.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Abilities/AbilityInventoryComponent.h"
#include "GameplayTypes/UnitTurnState.h"

EMedallionActState UnitActState::Resolve(const AUnit* Unit, const EUnitTurnState TurnState)
{
	const FUnitStatusContainer& Status = Unit->GetStats().Status;
	if (!Status.CanAct())
	{
		return EMedallionActState::CannotAct;
	}
	if (Status.IsFlankDelayed() && !Unit->GetAbilityInventory()->HasAbilityUsableWhileFlanking())
	{
		// Flanking promises the delay is ticking; a unit that cannot move is stuck
		return Status.CanMove() ? EMedallionActState::Flanking : EMedallionActState::CannotAct;
	}
	return TurnState == EUnitTurnState::Acted ? EMedallionActState::Acted : EMedallionActState::CanAct;
}
