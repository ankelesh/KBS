#include "UI/Tactical/HUD/Slots/UnitChargeSlot.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Common/Widgets/HudTextStyle.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UUnitChargeSlot::Setup(const FUnitChargeView& Charge, const FHudTextStyle& TextStyle)
{
	TextStyle.ApplyTo(*ChargeNameText);
	TextStyle.ApplyTo(*ChargeValueText);
	SetToolTipText(Charge.Name);
	ChargeNameText->SetText(Charge.Name);
	ChargeValueText->SetText(FText::AsNumber(Charge.Value));
	// Pooled slots are reused for other charges, so an icon-less charge must hide the previous icon
	UTexture2D* Icon = Charge.Icon.LoadSynchronous();
	ChargeIcon->SetBrushFromTexture(Icon);
	ChargeIcon->SetVisibility(Icon ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}
