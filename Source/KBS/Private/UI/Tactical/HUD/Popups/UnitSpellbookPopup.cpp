#include "UI/Tactical/HUD/Popups/UnitSpellbookPopup.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Tactical/HUD/Slots/ActiveAbilitySlot.h"
#include "UI/Tactical/HUD/Panels/AbilityTipPanel.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"

void UUnitSpellbookPopup::SetStyle(const UTacticalHudTheme* Theme)
{
	checkf(Theme, TEXT("UUnitSpellbookPopup: HUD theme is null"));
	HudTheme = Theme;
	Background->SetBrush(Theme->PopupCardBrush);
	TipPanel->SetStyle(Theme->AbilityTip.CardBrush, Theme->PanelText);
}

void UUnitSpellbookPopup::NativeConstruct()
{
	Super::NativeConstruct();

	AbilityGrid->SetSlotPadding(AbilitySlotPadding);
	AbilitySlots.Init(*this, AbilitySlotClass, *AbilityGrid, [this](UUserWidget& Created, const int32 Index)
	{
		UActiveAbilitySlot& AbilitySlot = *CastChecked<UActiveAbilitySlot>(&Created);
		AbilitySlot.Expand();
		AbilitySlot.SetIconSize(AbilityIconSize);
		AbilitySlot.OnClicked.AddUObject(this, &UUnitSpellbookPopup::OnAbilitySlotClicked);
		AbilitySlot.OnHoverChanged.AddUObject(this, &UUnitSpellbookPopup::OnAbilitySlotHovered);
		UUniformGridSlot* Cell = CastChecked<UUniformGridSlot>(AbilitySlot.Slot);
		Cell->SetRow(Index / Columns);
		Cell->SetColumn(Index % Columns);
	},
	[](UUserWidget& Hidden) { CastChecked<UActiveAbilitySlot>(&Hidden)->SetAbility(nullptr); });
	AbilitySlots.Prefill(InitialAbilitySlots);

	CloseButton->OnClicked.AddDynamic(this, &UUnitSpellbookPopup::OnCloseButtonClicked);

	// Modal: takes keyboard focus when shown
	SetIsFocusable(true);
}

void UUnitSpellbookPopup::NativeDestruct()
{
	CloseButton->OnClicked.RemoveDynamic(this, &UUnitSpellbookPopup::OnCloseButtonClicked);
	AbilitySlots.Release();
	Super::NativeDestruct();
}

FReply UUnitSpellbookPopup::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		OnCloseRequired.Broadcast();
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UUnitSpellbookPopup::SetupFromUnit(const UUnitViewModel* Unit)
{
	checkf(Unit, TEXT("UnitSpellbookPopup::SetupFromUnit - Unit is null"));
	Clear();
	PopulateAbilities(Unit);
}

void UUnitSpellbookPopup::Clear()
{
	TitleText->SetText(DefaultTitleText);
	TipPanel->Clear();
	AbilitySlots.HideAll();
}

void UUnitSpellbookPopup::PopulateAbilities(const UUnitViewModel* Unit)
{
	checkf(HudTheme, TEXT("UUnitSpellbookPopup: SetStyle must precede SetupFromUnit"));
	for (UAbilityViewModel* Ability : Unit->GetSpellbook())
	{
		UActiveAbilitySlot& AbilitySlot = AbilitySlots.Acquire<UActiveAbilitySlot>();
		AbilitySlot.SetStyle(HudTheme->AbilitySlot);
		AbilitySlot.SetAbility(Ability);
	}
}

void UUnitSpellbookPopup::OnCloseButtonClicked()
{
	OnCloseRequired.Broadcast();
}

void UUnitSpellbookPopup::OnAbilitySlotClicked(UAbilityViewModel* Ability)
{
	OnAbilityRequested.Broadcast(Ability);
	OnCloseRequired.Broadcast();
}

void UUnitSpellbookPopup::OnAbilitySlotHovered(UAbilityViewModel* Ability)
{
	if (Ability)
	{
		TipPanel->ShowAbility(Ability);
		return;
	}
	TipPanel->Clear();
}
