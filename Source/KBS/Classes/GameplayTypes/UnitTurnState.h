#pragma once
#include "CoreMinimal.h"
#include "UnitTurnState.generated.h"

// Where a unit stands in the current round's turn order
UENUM(BlueprintType)
enum class EUnitTurnState : uint8
{
	Queued,	// waiting for its turn, including after it waited
	Active,	// the current unit
	Acted	// done for this round, or not in the turn order at all
};
