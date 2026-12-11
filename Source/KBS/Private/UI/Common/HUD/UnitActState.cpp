#include "UI/Common/HUD/UnitActState.h"
#include "GameMechanics/Units/Unit.h"
#include "GameplayTypes/UnitTurnState.h"

EMedallionActState UnitActState::Resolve(const AUnit* Unit, const EUnitTurnState TurnState)
{
	if (Unit->GetStats().Status.IsFlankDelayed())
	{
		return EMedallionActState::Flanking;
	}
	if (!Unit->GetStats().Status.CanAct())
	{
		return EMedallionActState::CannotAct;
	}
	return TurnState == EUnitTurnState::Acted ? EMedallionActState::Acted : EMedallionActState::CanAct;
}
