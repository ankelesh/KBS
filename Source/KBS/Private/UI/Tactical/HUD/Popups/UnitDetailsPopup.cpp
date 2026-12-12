#include "UI/Tactical/HUD/Popups/UnitDetailsPopup.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Tactical/HUD/Snapshots/ActiveAbilitySlotSnapshot.h"
#include "UI/Tactical/HUD/Snapshots/BattleEffectSlotSnapshot.h"
#include "UI/Tactical/HUD/Slots/PassiveAbilitySlot.h"
#include "UI/Tactical/ViewModels/PassiveAbilityViewModel.h"
#include "UI/Tactical/HUD/Slots/WeaponSlot.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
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

	WeaponSlots.Init(*this, WeaponSlotClass, *WeaponList);
	ActiveAbilitySlots.Init(*this, ActiveAbilitySlotClass, *ActiveAbilityList);
	PassiveAbilitySlots.Init(*this, PassiveAbilitySlotClass, *PassiveAbilityList);
	EffectSlots.Init(*this, BattleEffectSlotClass, *EffectList);
	WeaponSlots.Prefill(InitialWeaponSlots);
	ActiveAbilitySlots.Prefill(InitialActiveAbilitySlots);
	PassiveAbilitySlots.Prefill(InitialPassiveAbilitySlots);
	EffectSlots.Prefill(InitialEffectSlots);

	ProgressionContainer->SetVisibility(ESlateVisibility::Collapsed);

	SetIsFocusable(true);
	CloseButton->OnClicked.AddDynamic(this, &UUnitDetailsPopup::HandleCloseClicked);
}

void UUnitDetailsPopup::NativeDestruct()
{
	CloseButton->OnClicked.RemoveDynamic(this, &UUnitDetailsPopup::HandleCloseClicked);
	WeaponSlots.Release();
	ActiveAbilitySlots.Release();
	PassiveAbilitySlots.Release();
	EffectSlots.Release();
	Super::NativeDestruct();
}

void UUnitDetailsPopup::SetStyle(const UTacticalHudTheme* Theme, const UHudVisualDefinition* Visual)
{
	checkf(Theme && Visual, TEXT("UUnitDetailsPopup: HUD theme or visual definition is null"));
	HudVisual = Visual;
	HudTheme = Theme;
	Card->SetBrush(Theme->DetailsCardBrush);
	Theme->UnitNameText.ApplyTo(*UnitNameText);
	ArmourRow->Configure(Theme->Armour, Theme->DamageSources, Visual->ArmourConfig);
	Statline->SetStyle(Theme->Statline);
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

void UUnitDetailsPopup::SetupFromUnit(const UUnitViewModel* Unit)
{
	checkf(Unit, TEXT("UUnitDetailsPopup::SetupFromUnit - Unit is null"));
	Clear();

	// Full art by design: the Center/Radius crop and mirroring are for medallions and small slots
	PortraitImage->SetBrushFromTexture(Unit->GetPortrait().Portrait);
	UnitNameText->SetText(Unit->GetName());
	UnitDescription->SetText(Unit->GetDescription());
	CurrentHealthText->SetText(FText::AsNumber(Unit->GetHealth().Current));
	MaxHealthText->SetText(FText::AsNumber(Unit->GetHealth().Maximum));

	ArmourRow->ApplySetup(ArmourSetup::Arrange(Unit->GetArmour(), HudVisual->ArmourConfig));
	Statline->ApplySetup(Unit->GetStatline());

	checkf(HudTheme, TEXT("UUnitDetailsPopup: SetStyle must precede SetupFromUnit"));
	for (const FWeaponDetailsView& Weapon : Unit->GetWeaponDetails())
	{
		UWeaponSlot& WeaponSlot = WeaponSlots.Acquire<UWeaponSlot>();
		WeaponSlot.SetStyle(HudTheme->EffectSlot);
		WeaponSlot.ApplySetup(Weapon);
	}
	for (const UAbilityViewModel* Ability : Unit->GetOptionalAbilities())
	{
		ActiveAbilitySlots.Acquire<UActiveAbilitySlotSnapshot>().SetupFromViewModel(Ability);
	}
	for (const UPassiveAbilityViewModel* Passive : Unit->GetPassives())
	{
		PassiveAbilitySlots.Acquire<UPassiveAbilitySlot>().Show(*Passive);
	}
	for (const FEffectBadgeSetup& Effect : Unit->GetEffectBadges())
	{
		UBattleEffectSlotSnapshot& EffectSlot = EffectSlots.Acquire<UBattleEffectSlotSnapshot>();
		EffectSlot.SetStyle(HudTheme->EffectSlot);
		EffectSlot.SetupFromBadge(Effect);
	}
}

void UUnitDetailsPopup::Clear()
{
	PortraitImage->SetBrushFromTexture(nullptr);
	UnitNameText->SetText(FText::GetEmpty());
	UnitDescription->SetText(FText::GetEmpty());
	CurrentHealthText->SetText(FText::GetEmpty());
	MaxHealthText->SetText(FText::GetEmpty());

	WeaponSlots.HideAll();
	ActiveAbilitySlots.HideAll();
	PassiveAbilitySlots.HideAll();
	EffectSlots.HideAll();
}
