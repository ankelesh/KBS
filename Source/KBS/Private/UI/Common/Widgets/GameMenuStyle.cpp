#include "UI/Common/Widgets/GameMenuStyle.h"
#include "Components/Button.h"

void FGameMenuStyle::ApplyTo(UButton& Button) const
{
	FButtonStyle Style = Button.GetStyle();
	Style.SetNormal(ButtonBrush).SetHovered(ButtonActiveBrush).SetPressed(ButtonActiveBrush);
	Button.SetStyle(Style);
}
