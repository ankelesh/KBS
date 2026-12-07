#include "UI/Tactical/HUD/Slots/ActionHistorySlot.h"
#include "GameMechanics/Units/Components/Config/UnitActionHistoryCmpConfig.h"
#include "Components/Image.h"

void UActionHistorySlot::SetupSlot(const FActionHistoryDisplay& Display, const FLinearColor& FrameColor, const bool bCrossedOut)
{
	checkf(Display.Icon, TEXT("UActionHistorySlot: display has no icon"));
	Icon->SetBrushFromTexture(Display.Icon);
	Frame->SetColorAndOpacity(FrameColor);
	StrikeLine->SetVisibility(bCrossedOut ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	static const FTextFormat TooltipFormat(INVTEXT("{0}\n{1}"));
	const FText Tooltip = Display.Description.IsEmpty()
		                      ? Display.Name
		                      : FText::Format(TooltipFormat, Display.Name, Display.Description);
	SetToolTipText(Tooltip);
	SetVisibility(ESlateVisibility::Visible);
}
