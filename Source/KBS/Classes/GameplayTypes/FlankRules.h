#pragma once
#include "CoreMinimal.h"
#include "GameplayTypes/GridCoordinates.h"
#include "GameplayTypes/TargetingDescriptor.h"
#include "GameplayTypes/TeamConstants.h"

struct KBS_API FFlankRules
{
	// Air cells in the flank columns still turn a unit to the centre, but give no bonus, block or delay
	static bool IsFlankPosition(const FTacCoordinates& Cell);

	// Delay a move adds on top of what is left. Ordinary pays for reaching the flank, Extra for going on to the rear;
	// an orthogonal neighbour is reached for free, a landing is discounted. Teleport, swap and push never ask.
	static int32 EntryPrice(const FTacCoordinates& From, const FTacCoordinates& To, EMovementPattern Pattern,
	                        int32 Ordinary, int32 Extra);

	// Flank cells an orthogonal or linear move can reach, on the mover's layer. Occupancy is the caller's business.
	static TArray<FTacCoordinates, TInlineAllocator<2>> ReachableFlankCells(const FTacCoordinates& From, ETeamSide Team);
};
