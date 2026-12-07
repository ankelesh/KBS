#pragma once

#include "CoreMinimal.h"
#include "UI/Common/Widgets/ArmourTypes.h"

struct FUnitDefenseStats;

// Single source of the armour row setups shown by the unit info panel and the unit details popup
namespace ArmourSetup
{
	// One setup per FArmourStyle::SlotOrder entry, in the same order
	KBS_API TArray<FArmourShieldSetup> FromDefense(const FUnitDefenseStats& Defense, const FArmourStyle& Style);
}
