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
