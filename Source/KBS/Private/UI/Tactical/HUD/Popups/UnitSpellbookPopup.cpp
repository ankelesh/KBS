#include "UI/Tactical/HUD/Popups/UnitSpellbookPopup.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Abilities/AbilityInventoryComponent.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"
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
	Super::NativeDestruct();
	Clear();

	// Unbind close button
	if (CloseButton)
	{
		CloseButton->OnClicked.RemoveDynamic(this, &UUnitSpellbookPopup::OnCloseButtonClicked);
	}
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

void UUnitSpellbookPopup::SetupFromUnit(AUnit* Unit)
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
		PooledSlot->OnAbilitySelected.RemoveDynamic(this, &UUnitSpellbookPopup::OnAbilitySlotClicked);
		PooledSlot->OnHoverChanged.RemoveDynamic(this, &UUnitSpellbookPopup::OnAbilitySlotHovered);
		PooledSlot->Clean();
		PooledSlot->RemoveFromParent();
	}
	AbilitySlotsInUse = 0;
}

void UUnitSpellbookPopup::PopulateAbilities(AUnit* Unit)
{
	checkf(Unit, TEXT("UnitSpellbookPopup::PopulateAbilities - Unit is null"));

	UAbilityInventoryComponent* AbilityInventory = Unit->GetAbilityInventory();
	checkf(AbilityInventory, TEXT("UnitSpellbookPopup::PopulateAbilities - Unit has no AbilityInventory"));

	// Get spellbook abilities
	TArray<UUnitAbility*> SpellbookAbilities = AbilityInventory->GetSpellbookAbilities();

	for (UUnitAbility* Ability : SpellbookAbilities)
	{
		if (!Ability) continue;

		const int32 Index = AbilitySlotsInUse;
		UActiveAbilitySlot* AbilitySlot = GetOrCreateAbilitySlot();
		AbilityGrid->AddChildToUniformGrid(AbilitySlot, Index / Columns, Index % Columns);
		AbilitySlot->SetAbility(Ability);
		AbilitySlot->SetVisibility(ESlateVisibility::Visible);
		AbilitySlot->OnAbilitySelected.AddDynamic(this, &UUnitSpellbookPopup::OnAbilitySlotClicked);
		AbilitySlot->OnHoverChanged.AddDynamic(this, &UUnitSpellbookPopup::OnAbilitySlotHovered);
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

void UUnitSpellbookPopup::OnAbilitySlotClicked(UUnitAbility* Ability)
{
	// Multiclick protection
	if (bIsProcessingClick) return;

	bIsProcessingClick = true;

	// Emit ability selection
	OnAbilitySelected.Broadcast(Ability);

	// Close popup (quits on ability click)
	OnCloseRequired.Broadcast();

	bIsProcessingClick = false;
}

void UUnitSpellbookPopup::OnAbilitySlotHovered(UUnitAbility* Ability)
{
	if (Ability)
	{
		TipPanel->ShowAbility(Ability);
		return;
	}
	TipPanel->Clear();
}
