#include "GameplayTypes/FlankRules.h"

bool FFlankRules::IsFlankPosition(const FTacCoordinates& Cell)
{
	return Cell.Layer == ETacGridLayer::Ground && Cell.IsFlankCell();
}
