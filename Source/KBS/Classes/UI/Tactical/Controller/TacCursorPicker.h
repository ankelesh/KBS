#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTypes/GridCoordinates.h"
#include "TacCursorPicker.generated.h"

class AUnit;
struct FHitResult;

// Translates the cursor of the owning player controller into units and grid cells.
UCLASS()
class KBS_API UTacCursorPicker : public UActorComponent
{
	GENERATED_BODY()

public:
	UTacCursorPicker();

	// Nearest unit under the cursor, or null.
	AUnit* FindUnitUnderCursor() const;
	// Resolves the cursor to the cell the player meant: any hit cell among PreferredCells wins.
	bool FindCellUnderCursor(const TArray<FTacCoordinates>& PreferredCells, FTacCoordinates& OutCell) const;

private:
	// Everything pickable under the cursor, nearest first.
	TArray<FHitResult> TraceUnderCursor() const;
	// Cells the unit occupies, the ones also under the cursor first.
	void AppendUnitCells(const AUnit& Unit, const TArray<FTacCoordinates>& GridCells,
	                     TArray<FTacCoordinates>& OutCells) const;
};
