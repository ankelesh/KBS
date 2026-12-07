#pragma once

#include "CoreMinimal.h"
#include "UI/Common/Widgets/MedallionTypes.h"

class AUnit;
enum class EUnitTurnState : uint8;

// Single source of the act state shown by the medallion and the team slot frame
namespace UnitActState
{
	KBS_API EMedallionActState Resolve(const AUnit* Unit, EUnitTurnState TurnState);
}
