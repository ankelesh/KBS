#include "UI/Tactical/HUD/Panels/HoveredUnitPanel.h"

void UHoveredUnitPanel::SetHoveredUnit(AUnit* Unit)
{
	if (Unit != GetUnit())
	{
		SetUnit(Unit);
	}
}
