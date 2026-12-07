#include "UI/Tactical/HUD/Popups/UnitDetailsPopup.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Tactical/HUD/Snapshots/ActiveAbilitySlotSnapshot.h"
#include "UI/Tactical/HUD/Snapshots/BattleEffectSlotSnapshot.h"
#include "UI/Tactical/HUD/Slots/PassiveAbilitySlot.h"
#include "UI/Tactical/HUD/Slots/WeaponSlot.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/ArmourSetup.h"
#include "UI/Common/Widgets/ArmourRowWidget.h"
#include "UI/Common/Widgets/StatlineWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"

void UUnitDetailsPopup::NativeConstruct()
{
	Super::NativeConstruct();

	InitializePools();

	ProgressionContainer->SetVisibility(ESlateVisibility::Collapsed);

	SetIsFocusable(true);
	CloseButton->OnClicked.AddDynamic(this, &UUnitDetailsPopup::HandleCloseClicked);
}

void UUnitDetailsPopup::NativeDestruct()
{
	CloseButton->OnClicked.RemoveDynamic(this, &UUnitDetailsPopup::HandleCloseClicked);
	ReleasePools();
	Super::NativeDestruct();
}

void UUnitDetailsPopup::SetStyle(UHudVisualDefinition* Visual)
{
	HudVisual = Visual;
	Card->SetBrushColor(Visual->PanelBackground);
	ArmourRow->SetStyle(Visual->Armour);
	Statline->SetStyle(Visual->Statline);
}

void UUnitDetailsPopup::HandleCloseClicked()
{
	OnCloseRequired.Broadcast();
}

FReply UUnitDetailsPopup::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		OnCloseRequired.Broadcast();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UUnitDetailsPopup::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		OnCloseRequired.Broadcast();
	}

	// Clicks on the card must not reach the HUD, which treats unhandled clicks as "outside the popup"
	return FReply::Handled();
}

void UUnitDetailsPopup::InitializePools()
{
	checkf(WeaponSlotClass && ActiveAbilitySlotClass && PassiveAbilitySlotClass && BattleEffectSlotClass,
	       TEXT("UUnitDetailsPopup: slot classes are not set in the Blueprint"));
	PrefillPool(WeaponSlotPool, InitialWeaponSlots, WeaponSlotClass, WeaponList);
	PrefillPool(ActiveAbilitySlotPool, InitialActiveAbilitySlots, ActiveAbilitySlotClass, ActiveAbilityList);
	PrefillPool(PassiveAbilitySlotPool, InitialPassiveAbilitySlots, PassiveAbilitySlotClass, PassiveAbilityList);
	PrefillPool(EffectSlotPool, InitialEffectSlots, BattleEffectSlotClass, EffectList);
}

// The HUD may be constructed again; pools are rebuilt then
void UUnitDetailsPopup::ReleasePools()
{
	WeaponList->ClearChildren();
	ActiveAbilityList->ClearChildren();
	PassiveAbilityList->ClearChildren();
	EffectList->ClearChildren();
	WeaponSlotPool.Empty();
	ActiveAbilitySlotPool.Empty();
	PassiveAbilitySlotPool.Empty();
	EffectSlotPool.Empty();
	WeaponSlotsInUse = 0;
	ActiveAbilitySlotsInUse = 0;
	PassiveAbilitySlotsInUse = 0;
	EffectSlotsInUse = 0;
}

template <typename TSlot>
void UUnitDetailsPopup::PrefillPool(TArray<TObjectPtr<TSlot>>& Pool, const int32 Count, TSubclassOf<TSlot> SlotClass,
                                    UPanelWidget* List)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		TSlot* NewSlot = CreateWidget<TSlot>(this, SlotClass);
		NewSlot->SetVisibility(ESlateVisibility::Collapsed);
		List->AddChild(NewSlot);
		Pool.Add(NewSlot);
	}
}

template <typename TSlot>
TSlot* UUnitDetailsPopup::AcquireSlot(TArray<TObjectPtr<TSlot>>& Pool, int32& InUse, TSubclassOf<TSlot> SlotClass,
                                      UPanelWidget* List)
{
	if (InUse == Pool.Num())
	{
		PrefillPool(Pool, 1, SlotClass, List);
	}
	return Pool[InUse++];
}

template <typename TSlot>
void UUnitDetailsPopup::ClearSlots(const TArray<TObjectPtr<TSlot>>& Pool, int32& InUse)
{
	for (int32 Index = 0; Index < InUse; ++Index)
	{
		Pool[Index]->Clear();
	}
	InUse = 0;
}

void UUnitDetailsPopup::SetupFromUnit(const UUnitViewModel* Unit)
{
	checkf(Unit, TEXT("UUnitDetailsPopup::SetupFromUnit - Unit is null"));
	Clear();

	PortraitImage->SetBrushFromTexture(Unit->GetPortrait().Portrait);
	UnitNameText->SetText(FText::FromString(Unit->GetName()));
	UnitDescription->SetText(Unit->GetDescription());
	CurrentHealthText->SetText(FText::AsNumber(Unit->GetHealth().Current));
	MaxHealthText->SetText(FText::AsNumber(Unit->GetHealth().Maximum));

	ArmourRow->ApplySetup(ArmourSetup::Arrange(Unit->GetArmour(), HudVisual->Armour));
	Statline->ApplySetup(Unit->GetStatline());

	for (const FWeaponDetailsView& Weapon : Unit->GetWeaponDetails())
	{
		AcquireSlot(WeaponSlotPool, WeaponSlotsInUse, WeaponSlotClass, WeaponList)->ApplySetup(Weapon);
	}
	for (const UAbilityViewModel* Ability : Unit->GetOptionalAbilities())
	{
		AcquireSlot(ActiveAbilitySlotPool, ActiveAbilitySlotsInUse, ActiveAbilitySlotClass, ActiveAbilityList)
			->SetupFromViewModel(Ability);
	}
	for (const FAbilityBadgeSetup& Passive : Unit->GetPassives())
	{
		AcquireSlot(PassiveAbilitySlotPool, PassiveAbilitySlotsInUse, PassiveAbilitySlotClass, PassiveAbilityList)
			->ApplySetup(Passive);
	}
	for (const FEffectBadgeSetup& Effect : Unit->GetEffectBadges())
	{
		AcquireSlot(EffectSlotPool, EffectSlotsInUse, BattleEffectSlotClass, EffectList)->SetupFromBadge(Effect);
	}
}

void UUnitDetailsPopup::Clear()
{
	PortraitImage->SetBrushFromTexture(nullptr);
	UnitNameText->SetText(FText::GetEmpty());
	UnitDescription->SetText(FText::GetEmpty());
	CurrentHealthText->SetText(FText::GetEmpty());
	MaxHealthText->SetText(FText::GetEmpty());

	ClearSlots(WeaponSlotPool, WeaponSlotsInUse);
	ClearSlots(ActiveAbilitySlotPool, ActiveAbilitySlotsInUse);
	ClearSlots(PassiveAbilitySlotPool, PassiveAbilitySlotsInUse);
	ClearSlots(EffectSlotPool, EffectSlotsInUse);
}
