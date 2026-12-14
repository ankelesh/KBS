#include "UI/Common/Widgets/GameMenuStyle.h"
#include "Components/Button.h"
#include "Components/Slider.h"

void FGameMenuStyle::ApplyTo(UButton& Button) const
{
	FButtonStyle Style = Button.GetStyle();
	Style.SetNormal(ButtonBrush).SetHovered(ButtonActiveBrush).SetPressed(ButtonActiveBrush);
	Button.SetStyle(Style);
}

void FGameMenuStyle::ApplyTo(USlider& Slider) const
{
	FSliderStyle Style = Slider.GetWidgetStyle();
	Style.SetNormalBarImage(SliderBarBrush).SetHoveredBarImage(SliderBarBrush)
	     .SetNormalThumbImage(SliderThumbBrush).SetHoveredThumbImage(SliderThumbActiveBrush);
	Slider.SetWidgetStyle(Style);
}
