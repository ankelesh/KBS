#include "GameplayTypes/FlankCellDefinitions.h"
#include "GameplayTypes/FlankRules.h"

const TArray<int32> FFlankCellDefinitions::CenterColumns = {1, 2, 3};
bool FFlankCellDefinitions::IsAttackerFlank(FTacCoordinates Cell)
{
	return (Cell.Col == FlankColLeft || Cell.Col == FlankColRight) && Cell.Row >= FlankEntranceBottom;
}

bool FFlankCellDefinitions::IsDefenderFlank(FTacCoordinates Cell)
{
	return (Cell.Col == FlankColLeft || Cell.Col == FlankColRight) && Cell.Row <= FlankEntranceTop;
}

bool FFlankCellDefinitions::IsCenterLineCell(FTacCoordinates Cell)
{
	switch (Cell.Col)
	{
	case 1:
	case 2:
	case 3:
		return true;
	default:
		return false;
	}
}

bool FFlankCellDefinitions::IsEntranceCell(FTacCoordinates Cell)
{
	return (Cell.Col == FlankColLeft || Cell.Col == FlankColRight) && (Cell.Row == FlankEntranceTop || Cell.Row ==
		FlankEntranceBottom);
}

FTacCoordinates FFlankCellDefinitions::GetAdjacentNormalCell(FTacCoordinates Cell)
{
	const int32 NormalCol = (Cell.Col == FlankColLeft) ? FlankColLeft + 1 : FlankColRight - 1;
	return FTacCoordinates(Cell.Row, NormalCol, Cell.Layer);
}

FTacCoordinates FFlankCellDefinitions::GetEntranceBlockedCell(FTacCoordinates Cell)
{
	if (IsEntranceCell(Cell) && FFlankRules::IsFlankPosition(Cell))
	{
		const int32 RearRow = (Cell.Row == FlankEntranceTop) ? FlankRearTop : FlankRearBottom;
		return GetAdjacentNormalCell(FTacCoordinates(RearRow, Cell.Col, Cell.Layer));
	}
	return FTacCoordinates::Invalid();
}
