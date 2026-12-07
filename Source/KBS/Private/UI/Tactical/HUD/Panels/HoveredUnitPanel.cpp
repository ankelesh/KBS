#include "UI/Tactical/HUD/Panels/HoveredUnitPanel.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"

UE::FieldNotification::FFieldId UHoveredUnitPanel::GetShownUnitField() const
{
	return UBattleViewModel::FFieldNotificationClassDescriptor::HoveredUnit;
}
