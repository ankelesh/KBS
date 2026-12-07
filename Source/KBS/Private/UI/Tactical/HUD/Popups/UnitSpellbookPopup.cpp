#include "UI/Tactical/HUD/Popups/UnitSpellbookPopup.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Tactical/HUD/Slots/ActiveAbilitySlot.h"
#include "UI/Tactical/HUD/Panels/AbilityTipPanel.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"

DEFINE_LOG_CATEGORY(LogKBSUI);

void UUnitSpellbookPopup::NativeConstruct()
{
	Super::NativeConstruct();

	// Pre-create widget pool
	InitializePools();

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
	ReleasePools();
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

void UUnitSpellbookPopup::InitializePools()
{
	checkf(AbilitySlotClass, TEXT("UnitSpellbookPopup: AbilitySlotClass is not set"));
	AbilityGrid->SetSlotPadding(AbilitySlotPadding);
	for (int32 i = 0; i < InitialAbilitySlots; ++i)
	{
		AbilitySlotPool.Add(CreateAbilitySlot());
	}
}

void UUnitSpellbookPopup::ReleasePools()
{
	Clear();
	AbilitySlotPool.Reset();
}

UActiveAbilitySlot* UUnitSpellbookPopup::CreateAbilitySlot()
{
	UActiveAbilitySlot* NewSlot = CreateWidget<UActiveAbilitySlot>(this, AbilitySlotClass);
	NewSlot->Expand();
	NewSlot->SetIconSize(AbilityIconSize);
	NewSlot->SetVisibility(ESlateVisibility::Collapsed);
	return NewSlot;
}

UActiveAbilitySlot* UUnitSpellbookPopup::GetOrCreateAbilitySlot()
{
	if (AbilitySlotsInUse == AbilitySlotPool.Num())
	{
		AbilitySlotPool.Add(CreateAbilitySlot());
	}
	return AbilitySlotPool[AbilitySlotsInUse++];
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
	// Clean and hide all currently used slots
	for (int32 i = 0; i < AbilitySlotsInUse; ++i)
	{
		UActiveAbilitySlot* PooledSlot = AbilitySlotPool[i];
		PooledSlot->OnClicked.RemoveAll(this);
		PooledSlot->OnHoverChanged.RemoveAll(this);
		PooledSlot->SetAbility(nullptr);
		PooledSlot->RemoveFromParent();
	}
	AbilitySlotsInUse = 0;
}

void UUnitSpellbookPopup::PopulateAbilities(const UUnitViewModel* Unit)
{
	for (UAbilityViewModel* Ability : Unit->GetSpellbook())
	{
		const int32 Index = AbilitySlotsInUse;
		UActiveAbilitySlot* AbilitySlot = GetOrCreateAbilitySlot();
		AbilityGrid->AddChildToUniformGrid(AbilitySlot, Index / Columns, Index % Columns);
		AbilitySlot->SetAbility(Ability);
		AbilitySlot->SetVisibility(ESlateVisibility::Visible);
		AbilitySlot->OnClicked.AddUObject(this, &UUnitSpellbookPopup::OnAbilitySlotClicked);
		AbilitySlot->OnHoverChanged.AddUObject(this, &UUnitSpellbookPopup::OnAbilitySlotHovered);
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
