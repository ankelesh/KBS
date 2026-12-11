#include "UI/Tactical/HUD/Panels/UnitChargePanel.h"
#include "UI/Tactical/HUD/Slots/UnitChargeSlot.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"

void UUnitChargePanel::NativeConstruct()
{
	Super::NativeConstruct();
	ChargeSlots.Init(*this, ChargeSlotClass, *ChargeSlotContainer);
}

void UUnitChargePanel::NativeDestruct()
{
	BattleBindings.Reset();
	UnitBindings.Reset();
	ChargeSlots.Release();
	Super::NativeDestruct();
}

void UUnitChargePanel::Init(const FTacticalHudContext& Context)
{
	ChargeCard->SetBrush(Context.Visual->MechanicCardBrush);
	TextStyle = Context.Visual->PanelText;
	TextStyle.ApplyTo(*ChargesHeader);
	Battle = Context.ViewModels->GetBattle();
	BattleBindings.Reset();
	BattleBindings.Bind(Battle, UBattleViewModel::FFieldNotificationClassDescriptor::CurrentUnit, this, &ThisClass::HandleCurrentUnitChanged);
}

void UUnitChargePanel::HandleCurrentUnitChanged()
{
	UnitBindings.Reset();
	ShownUnit = Battle->GetCurrentUnit();
	if (!ShownUnit)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	UnitBindings.Bind(ShownUnit, UUnitViewModel::FFieldNotificationClassDescriptor::Charges, this, &ThisClass::HandleChargesChanged);
}

void UUnitChargePanel::HandleChargesChanged()
{
	TArray<const FUnitChargeView*> Shown;
	const TArray<FUnitChargeView>& Charges = ShownUnit->GetCharges();
	if (TagsToDisplay.IsEmpty())
	{
		for (const FUnitChargeView& Charge : Charges)
		{
			Shown.Add(&Charge);
		}
	}
	else
	{
		for (const FGameplayTag& Tag : TagsToDisplay)
		{
			if (const FUnitChargeView* Charge = Charges.FindByPredicate([&Tag](const FUnitChargeView& C) { return C.Tag == Tag; }))
			{
				Shown.Add(Charge);
			}
		}
	}

	if (Shown.IsEmpty())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	ChargeSlots.HideAll();
	for (const FUnitChargeView* Charge : Shown)
	{
		ChargeSlots.Acquire<UUnitChargeSlot>().Setup(*Charge, TextStyle);
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}
