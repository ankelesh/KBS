#include "UI/Common/Widgets/ArmourRowWidget.h"
#include "UI/Common/Widgets/ArmourShieldWidget.h"
#include "Components/HorizontalBox.h"

void UArmourRowWidget::Configure(const FArmourStyle& Style, const FDamageSourceColors& Colors, const FArmourConfig& Config)
{
	checkf(ShieldClass, TEXT("UArmourRowWidget: ShieldClass is required"));
	ShieldContainer->ClearChildren();
	Shields.Reset();
	SlotOrder = Config.SlotOrder;
	for (int32 Index = 0; Index < Config.SlotOrder.Num(); ++Index)
	{
		UArmourShieldWidget* Shield = CreateWidget<UArmourShieldWidget>(this, ShieldClass);
		Shield->Configure(Style, Colors, Config);
		ShieldContainer->AddChildToHorizontalBox(Shield);
		Shields.Add(Shield);
	}
}

void UArmourRowWidget::ApplySetup(const TArray<FArmourShieldSetup>& Setups)
{
	checkf(Setups.Num() == Shields.Num(), TEXT("UArmourRowWidget: %d setups for %d slots"), Setups.Num(), Shields.Num());
	for (int32 Index = 0; Index < Shields.Num(); ++Index)
	{
		checkf(Setups[Index].Source == SlotOrder[Index], TEXT("UArmourRowWidget: setup %d has source %d, slot expects %d"),
			Index, static_cast<int32>(Setups[Index].Source), static_cast<int32>(SlotOrder[Index]));
		Shields[Index]->ApplySetup(Setups[Index]);
	}
}
