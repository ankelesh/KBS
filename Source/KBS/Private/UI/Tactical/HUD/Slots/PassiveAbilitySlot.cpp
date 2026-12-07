#include "UI/Tactical/HUD/Slots/PassiveAbilitySlot.h"
#include "UI/Common/Widgets/AbilityBadgeSetup.h"
#include "Components/Image.h"

void UPassiveAbilitySlot::ApplySetup(const FAbilityBadgeSetup& Setup)
{
	AbilityIcon->SetBrushFromTexture(Setup.Icon);
	SetToolTipText(Setup.Tooltip);
	SetVisibility(ESlateVisibility::Visible);
}

void UPassiveAbilitySlot::Clear()
{
	SetToolTipText(FText::GetEmpty());
	SetVisibility(ESlateVisibility::Collapsed);
}
