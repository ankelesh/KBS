#include "GameplayTypes/TeamFormation.h"
#include "GameMechanics/Units/UnitDefinition.h"

bool FTeamFormation::IsLaneSpanned(int32 Lane) const
{
	const UUnitDefinition* Front = GetUnit(Lane, FBattleUnitPlacement::FrontRank);
	return Front && Front->UnitSize > 1;
}

bool FTeamFormation::CanPlace(const UUnitDefinition* Definition, int32 Lane, int32 Rank) const
{
	checkf(Definition, TEXT("FTeamFormation::CanPlace: null definition"));
	if (Definition->UnitSize > 1)
	{
		return !GetUnit(Lane, FBattleUnitPlacement::FrontRank) && !GetUnit(Lane, FBattleUnitPlacement::RearRank);
	}
	return !GetUnit(Lane, Rank);
}

bool FTeamFormation::TryPlace(UUnitDefinition* Definition, int32 Lane, int32 Rank)
{
	if (!CanPlace(Definition, Lane, Rank))
	{
		return false;
	}
	if (Definition->UnitSize > 1)
	{
		Cells[CellIndex(Lane, FBattleUnitPlacement::FrontRank)] = Definition;
		Cells[CellIndex(Lane, FBattleUnitPlacement::RearRank)] = Definition;
	}
	else
	{
		Cells[CellIndex(Lane, Rank)] = Definition;
	}
	return true;
}

void FTeamFormation::Remove(int32 Lane, int32 Rank)
{
	if (IsLaneSpanned(Lane))
	{
		Cells[CellIndex(Lane, FBattleUnitPlacement::FrontRank)] = nullptr;
		Cells[CellIndex(Lane, FBattleUnitPlacement::RearRank)] = nullptr;
		return;
	}
	Cells[CellIndex(Lane, Rank)] = nullptr;
}

TArray<FBattleUnitPlacement> FTeamFormation::BuildPlacements() const
{
	TArray<FBattleUnitPlacement> Result;
	for (int32 Lane = 0; Lane < FBattleUnitPlacement::Lanes; ++Lane)
	{
		const int32 RankCount = IsLaneSpanned(Lane) ? 1 : FBattleUnitPlacement::Ranks;
		for (int32 Rank = 0; Rank < RankCount; ++Rank)
		{
			if (UUnitDefinition* Definition = GetUnit(Lane, Rank))
			{
				Result.Add({Definition, Lane, Rank, ETacGridLayer::Ground});
			}
		}
	}
	return Result;
}
