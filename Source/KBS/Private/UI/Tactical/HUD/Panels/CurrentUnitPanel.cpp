#include "UI/Tactical/HUD/Panels/CurrentUnitPanel.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"

UE::FieldNotification::FFieldId UCurrentUnitPanel::GetShownUnitField() const
{
	return UBattleViewModel::FFieldNotificationClassDescriptor::CurrentUnit;
}
