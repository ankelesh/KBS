#include "UI/Tactical/HUD/Popups/UnitSpellbookPopup.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Tactical/HUD/Slots/ActiveAbilitySlot.h"
#include "UI/Tactical/HUD/Panels/AbilityTipPanel.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"

DEFINE_LOG_CATEGORY(LogKBSUI);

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
	});
	AbilitySlots.Prefill(InitialAbilitySlots);

	// Bind close button
	if (CloseButton)
	{
		CloseButton->OnClicked.AddDynamic(this, &UUnitSpellbookPopup::OnCloseButtonClicked);
	}

	// Make widget focusable for modal behavior
	SetIsFocusable(true);
}

void UUnitSpellbookPopup::NativeDestruct()
{
	if (CloseButton)
	{
		CloseButton->OnClicked.RemoveDynamic(this, &UUnitSpellbookPopup::OnCloseButtonClicked);
	}
	Clear();
	AbilitySlots.Release();
	Super::NativeDestruct();
}

FReply UUnitSpellbookPopup::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Right-click anywhere closes the popup
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		if (!bIsProcessingClick)
		{
			bIsProcessingClick = true;
			OnCloseRequired.Broadcast();
			bIsProcessingClick = false;
		}
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UUnitSpellbookPopup::SetupFromUnit(const UUnitViewModel* Unit)
{
	checkf(Unit, TEXT("UnitSpellbookPopup::SetupFromUnit - Unit is null"));

	// Clear existing data first
	Clear();

	// Re-read inventory and regenerate slots
	PopulateAbilities(Unit);

	// Reset multiclick protection
	bIsProcessingClick = false;
}

void UUnitSpellbookPopup::Clear()
{
	// Clear title
	if (TitleText)
	{
		TitleText->SetText(DefaultTitleText);
	}

	TipPanel->Clear();

	// Reset dynamic widgets (hides them, doesn't destroy)
	ResetAbilitySlots();

	// Reset multiclick protection
	bIsProcessingClick = false;
}

void UUnitSpellbookPopup::ResetAbilitySlots()
{
	// Releases the ability VM bindings of the hidden slots
	AbilitySlots.ForEachShown<UActiveAbilitySlot>([](UActiveAbilitySlot& AbilitySlot) { AbilitySlot.SetAbility(nullptr); });
	AbilitySlots.HideAll();
}

void UUnitSpellbookPopup::PopulateAbilities(const UUnitViewModel* Unit)
{
	for (UAbilityViewModel* Ability : Unit->GetSpellbook())
	{
		AbilitySlots.Acquire<UActiveAbilitySlot>().SetAbility(Ability);
	}
}

void UUnitSpellbookPopup::OnCloseButtonClicked()
{
	// Multiclick protection
	if (bIsProcessingClick) return;

	bIsProcessingClick = true;
	OnCloseRequired.Broadcast();
	bIsProcessingClick = false;
}

void UUnitSpellbookPopup::OnAbilitySlotClicked(UAbilityViewModel* Ability)
{
	// Multiclick protection
	if (bIsProcessingClick) return;

	bIsProcessingClick = true;

	// Emit ability selection
	OnAbilityRequested.Broadcast(Ability);

	// Close popup (quits on ability click)
	OnCloseRequired.Broadcast();

	bIsProcessingClick = false;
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
