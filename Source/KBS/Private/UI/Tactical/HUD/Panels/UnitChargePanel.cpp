#include "UI/Tactical/HUD/Panels/UnitChargePanel.h"
#include "UI/Tactical/HUD/Slots/UnitChargeSlot.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "Components/HorizontalBox.h"

void UUnitChargePanel::NativeConstruct()
{
	Super::NativeConstruct();
	checkf(ChargeSlotClass, TEXT("ChargeSlotClass not set in UnitChargePanel"));
}

void UUnitChargePanel::NativeDestruct()
{
	BattleBindings.Reset();
	UnitBindings.Reset();
	Super::NativeDestruct();
}

void UUnitChargePanel::Init(const FTacticalHudContext& Context)
{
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

	TArray<FGameplayTag> NewTags;
	for (const FUnitChargeView* Charge : Shown)
	{
		NewTags.Add(Charge->Tag);
	}
	if (NewTags != ShownTags)
	{
		ChargeSlotContainer->ClearChildren();
		Slots.Reset();
		for (int32 i = 0; i < NewTags.Num(); ++i)
		{
			UUnitChargeSlot* ChargeSlot = CreateWidget<UUnitChargeSlot>(this, ChargeSlotClass);
			ChargeSlotContainer->AddChild(ChargeSlot);
			Slots.Add(ChargeSlot);
		}
		ShownTags = MoveTemp(NewTags);
	}

	for (int32 i = 0; i < Shown.Num(); ++i)
	{
		Slots[i]->Setup(*Shown[i]);
	}
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}
