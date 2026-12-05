#pragma once
#include "CoreMinimal.h"
#include "GameplayTypes/TacticalBattleSetup.h"
#include "TeamFormation.generated.h"

class UUnitDefinition;

// Editable deployment of one team: Lanes x Ranks cells. A 2-cell unit fills both ranks of its lane.
USTRUCT()
struct KBS_API FTeamFormation
{
	GENERATED_BODY()

	FTeamFormation() { Cells.Init(nullptr, FBattleUnitPlacement::Lanes * FBattleUnitPlacement::Ranks); }

	UUnitDefinition* GetUnit(int32 Lane, int32 Rank) const { return Cells[CellIndex(Lane, Rank)]; }
	// True when the lane is held by a single 2-cell unit (not by two copies of a 1-cell one).
	bool IsLaneSpanned(int32 Lane) const;
	bool CanPlace(const UUnitDefinition* Definition, int32 Lane, int32 Rank) const;
	bool TryPlace(UUnitDefinition* Definition, int32 Lane, int32 Rank);
	void Remove(int32 Lane, int32 Rank);
	TArray<FBattleUnitPlacement> BuildPlacements() const;

private:
	static int32 CellIndex(int32 Lane, int32 Rank) { return Rank * FBattleUnitPlacement::Lanes + Lane; }

	UPROPERTY()
	TArray<TObjectPtr<UUnitDefinition>> Cells;
};
