#include "UI/Tactical/Controller/TacCursorPicker.h"
#include "GameMechanics/Tactical/Grid/TacBattleGrid.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Units/Unit.h"
#include "GameplayTypes/CollisionChannels.h"
#include "GameFramework/PlayerController.h"

UTacCursorPicker::UTacCursorPicker()
{
	PrimaryComponentTick.bCanEverTick = false;
}

TArray<FHitResult> UTacCursorPicker::TraceUnderCursor() const
{
	const APlayerController* Controller = CastChecked<APlayerController>(GetOwner());
	TArray<FHitResult> Hits;
	FVector Origin;
	FVector Direction;
	if (Controller->DeprojectMousePositionToWorld(Origin, Direction))
	{
		// Every pickable component overlaps, so the multi trace reports all of them.
		GetWorld()->LineTraceMultiByChannel(Hits, Origin, Origin + Direction * Controller->HitResultTraceDistance,
		                                    ECC_TacPick);
	}
	return Hits;
}

AUnit* UTacCursorPicker::FindUnitUnderCursor() const
{
	for (const FHitResult& Hit : TraceUnderCursor())
	{
		if (AUnit* Unit = Cast<AUnit>(Hit.GetActor()))
		{
			return Unit;
		}
	}
	return nullptr;
}

bool UTacCursorPicker::FindCellUnderCursor(const TArray<FTacCoordinates>& PreferredCells, FTacCoordinates& OutCell) const
{
	TArray<const AUnit*> Units;
	TArray<FTacCoordinates> GridCells;
	for (const FHitResult& Hit : TraceUnderCursor())
	{
		if (const AUnit* Unit = Cast<AUnit>(Hit.GetActor()))
		{
			Units.AddUnique(Unit);
		}
		else if (const ATacBattleGrid* Grid = Cast<ATacBattleGrid>(Hit.GetActor()))
		{
			FTacCoordinates Cell;
			if (Grid->FindCellByComponent(Hit.GetComponent(), Cell))
			{
				GridCells.Add(Cell);
			}
		}
	}

	TArray<FTacCoordinates> UnitCells;
	for (const AUnit* Unit : Units)
	{
		AppendUnitCells(*Unit, GridCells, UnitCells);
	}

	// Units first: a model in front of a cell is what the player is pointing at.
	TArray<FTacCoordinates> Candidates = UnitCells;
	Candidates.Append(GridCells);
	if (Candidates.IsEmpty())
	{
		return false;
	}

	for (const FTacCoordinates& Candidate : Candidates)
	{
		if (PreferredCells.Contains(Candidate))
		{
			OutCell = Candidate;
			return true;
		}
	}

	// Nothing preferred: take the unit, then the ground cell, so an air box never shadows the floor.
	if (!UnitCells.IsEmpty())
	{
		OutCell = UnitCells[0];
		return true;
	}
	const FTacCoordinates* GroundCell = GridCells.FindByPredicate(
		[](const FTacCoordinates& Cell) { return Cell.Layer == ETacGridLayer::Ground; });
	OutCell = GroundCell ? *GroundCell : GridCells[0];
	return true;
}

void UTacCursorPicker::AppendUnitCells(const AUnit& Unit, const TArray<FTacCoordinates>& GridCells,
                                       TArray<FTacCoordinates>& OutCells) const
{
	const FUnitGridMetadata& Metadata = Unit.GetGridMetadata();
	if (!Metadata.IsOnField())
	{
		// A corpse occupies the ground under its last primary cell; other off-field units occupy nothing.
		if (GetWorld()->GetSubsystem<UTacGridSubsystem>()->IsCorpse(&Unit))
		{
			OutCells.Add(FTacCoordinates(Metadata.Coords.Row, Metadata.Coords.Col, ETacGridLayer::Ground));
		}
		return;
	}

	TArray<FTacCoordinates, TInlineAllocator<2>> Occupied = {Metadata.Coords};
	if (Metadata.HasExtraCell())
	{
		Occupied.Add(Metadata.ExtraCell);
	}

	for (const FTacCoordinates& Cell : GridCells)
	{
		if (Occupied.Contains(Cell))
		{
			OutCells.Add(Cell);
		}
	}
	for (const FTacCoordinates& Cell : Occupied)
	{
		OutCells.AddUnique(Cell);
	}
}
