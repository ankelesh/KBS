#include "GameplayTypes/FlankRules.h"
#include "GameplayTypes/CombatConstants.h"
#include "GameplayTypes/FlankCellDefinitions.h"

bool FFlankRules::IsFlankPosition(const FTacCoordinates& Cell)
{
	return Cell.Layer == ETacGridLayer::Ground && Cell.IsFlankCell();
}

int32 FFlankRules::EntryPrice(const FTacCoordinates& From, const FTacCoordinates& To, EMovementPattern Pattern,
                              int32 Ordinary, int32 Extra)
{
	if (!IsFlankPosition(To))
		return 0;

	const bool bToEntrance = FFlankCellDefinitions::IsEntranceCell(To);
	if (From.Layer == ETacGridLayer::Air)
	{
		return FMath::Max(0, bToEntrance ? Ordinary - AIR_ENTRY_ORDINARY_DISCOUNT : Extra - AIR_ENTRY_EXTRA_DISCOUNT);
	}
	if (Pattern == EMovementPattern::AnyToAny)
		return 0;
	if (IsFlankPosition(From))
		return bToEntrance ? 0 : Extra;

	const bool bNeighbour = FMath::Abs(From.Row - To.Row) + FMath::Abs(From.Col - To.Col) == 1;
	if (bNeighbour)
		return 0;
	return bToEntrance ? Ordinary : Ordinary + Extra;
}

TArray<FTacCoordinates, TInlineAllocator<2>> FFlankRules::ReachableFlankCells(const FTacCoordinates& From,
                                                                              ETeamSide Team)
{
	using F = FFlankCellDefinitions;
	TArray<FTacCoordinates, TInlineAllocator<2>> Cells;

	// From a flank cell: entrance <-> rear on the same side
	if (From.IsFlankCell())
	{
		const bool bTop = From.Row < F::CenterRow;
		const int32 Row = F::IsEntranceCell(From)
			                  ? (bTop ? F::FlankRearTop : F::FlankRearBottom)
			                  : (bTop ? F::FlankEntranceTop : F::FlankEntranceBottom);
		Cells.Emplace(Row, From.Col, From.Layer);
		return Cells;
	}

	// From any row of the neighbouring lane column: the team's entrance and rear
	if (From.Col == F::EntranceLeftClosestCol || From.Col == F::EntranceRightClosestCol)
	{
		const int32 Col = From.Col == F::EntranceLeftClosestCol ? F::FlankColLeft : F::FlankColRight;
		const bool bAttacker = Team == ETeamSide::Attacker;
		Cells.Emplace(bAttacker ? F::FlankEntranceBottom : F::FlankEntranceTop, Col, From.Layer);
		Cells.Emplace(bAttacker ? F::FlankRearBottom : F::FlankRearTop, Col, From.Layer);
	}
	return Cells;
}
