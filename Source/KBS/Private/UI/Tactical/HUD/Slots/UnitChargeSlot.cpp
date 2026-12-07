#include "UI/Tactical/HUD/Slots/UnitChargeSlot.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

void UUnitChargeSlot::Setup(const FUnitChargeView& Charge)
{
	SetToolTipText(Charge.Name);
	ChargeNameText->SetText(Charge.Name);
	ChargeValueText->SetText(FText::AsNumber(Charge.Value));
	if (!Charge.Icon.IsNull())
	{
		ChargeIcon->SetBrushFromTexture(Charge.Icon.LoadSynchronous());
	}
}
