#pragma once

#include "CoreMinimal.h"
#include "UI/Common/Widgets/ArmourTypes.h"

struct FUnitDefenseStats;

// Single source of the armour row setups shown by the unit info panel and the unit details popup
namespace ArmourSetup
{
	// One setup per damage source (None excluded), in enum order; style-independent, for ViewModels
	KBS_API TArray<FArmourShieldSetup> AllSources(const FUnitDefenseStats& Defense);

	// Picks the config's SlotOrder entries out of AllSources
	KBS_API TArray<FArmourShieldSetup> Arrange(const TArray<FArmourShieldSetup>& All, const FArmourConfig& Config);
}
