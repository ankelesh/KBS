#include "UI/Common/Widgets/HudTextStyle.h"
#include "Components/TextBlock.h"

void FHudTextStyle::ApplyTo(UTextBlock& Text) const
{
	FSlateFontInfo Font = Text.GetFont();
	Font.OutlineSettings.OutlineSize = OutlineSize;
	Font.OutlineSettings.OutlineColor = OutlineColor;
	Text.SetFont(Font);
	Text.SetColorAndOpacity(FSlateColor(Color));
}
