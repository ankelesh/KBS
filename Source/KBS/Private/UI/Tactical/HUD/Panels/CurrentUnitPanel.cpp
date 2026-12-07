#include "UI/Tactical/HUD/Panels/CurrentUnitPanel.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"

UE::FieldNotification::FFieldId UCurrentUnitPanel::GetShownUnitField() const
{
	return UBattleViewModel::FFieldNotificationClassDescriptor::CurrentUnit;
}

UUnitViewModel* UCurrentUnitPanel::GetShownUnit(const UBattleViewModel& InBattle) const
{
	return InBattle.GetCurrentUnit();
}
