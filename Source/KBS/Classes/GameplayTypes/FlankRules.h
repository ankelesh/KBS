#pragma once
#include "CoreMinimal.h"
#include "GameplayTypes/GridCoordinates.h"

struct KBS_API FFlankRules
{
	// Air cells in the flank columns still turn a unit to the centre, but give no bonus, block or delay
	static bool IsFlankPosition(const FTacCoordinates& Cell);
};
