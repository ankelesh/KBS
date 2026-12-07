#include "UI/Tactical/HUD/Panels/AbilityPanel.h"
#include "UI/Tactical/HUD/Panels/AbilityTipPanel.h"
#include "UI/Tactical/HUD/Slots/ActiveAbilitySlot.h"
#include "UI/Tactical/HUD/Snapshots/ActiveAbilitySlotSnapshot.h"
#include "UI/Tactical/HUD/TacticalHUD.h"
#include "UI/Tactical/HUD/Popups/UnitSpellbookPopup.h"
#include "UI/Tactical/Controller/TacticalGameController.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Abilities/AbilityInventoryComponent.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "Components/HorizontalBox.h"
#include "Components/Button.h"
#include "Components/SizeBox.h"
#include "UI/Common/HUD/HudVisualDefinition.h"

namespace
{
	const TCHAR* DefaultSlotHotkeys[] = {TEXT("1"), TEXT("2"), TEXT("3"), TEXT("4"), TEXT("5")};
	const TCHAR* OptionalSlotHotkeys[] = {TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("R"), TEXT("T")};
}

void UAbilityPanel::NativeConstruct()
{
	Super::NativeConstruct();

	checkf(AttackSlot && MoveSlot && WaitSlot && DefendSlot && FleeSlot, TEXT("Default ability slots not bound in AbilityPanel"));
	checkf(OptionalAbilitiesContainer, TEXT("OptionalAbilitiesContainer not bound in AbilityPanel"));
	checkf(ActiveAbilitySlotsContainer, TEXT("ActiveAbilitySlotsContainer not bound in AbilityPanel"));
	checkf(SpellbookContainer && SpellbookButton && SpellbookSpellSlot, TEXT("Spellbook widgets not bound in AbilityPanel"));
	checkf(TipPanel && TipBox && MainRow, TEXT("TipPanel, TipBox or MainRow not bound in AbilityPanel"));
	static_assert(UE_ARRAY_COUNT(OptionalSlotHotkeys) == MAX_ACTIVE_ABILITY_SLOTS);
	checkf(ActiveAbilitySlotClass, TEXT("ActiveAbilitySlotClass not set in AbilityPanel"));

	// Get subsystems - check once on init
	UWorld* World = GetWorld();
	checkf(World, TEXT("World is null in AbilityPanel::NativeConstruct"));

	TurnSubsystem = World->GetSubsystem<UTacTurnSubsystem>();
	checkf(TurnSubsystem, TEXT("TacTurnSubsystem not found"));

	GridSubsystem = World->GetSubsystem<UTacGridSubsystem>();
	checkf(GridSubsystem, TEXT("TacGridSubsystem not found"));

	// Get owning HUD
	APlayerController* PC = GetOwningPlayer();
	checkf(PC, TEXT("PlayerController is null in AbilityPanel::NativeConstruct"));

	ATacticalGameController* TacticalController = Cast<ATacticalGameController>(PC);
	checkf(TacticalController, TEXT("TacticalGameController not found in AbilityPanel"));

	OwningHUD = TacticalController->GetTacticalHUD();
	checkf(OwningHUD, TEXT("OwningHUD not found in AbilityPanel"));

	TipPanel->SetMinimized(OwningHUD->GetHudVisual()->AbilityTip.bCollapsedByDefault);

	TArray<UActiveAbilitySlot*> DefaultSlots = GetDefaultSlots();
	for (int32 i = 0; i < DefaultSlots.Num(); ++i)
	{
		DefaultSlots[i]->OnAbilitySelected.AddDynamic(this, &UAbilityPanel::ForwardSelection);
		DefaultSlots[i]->OnHoverChanged.AddDynamic(this, &UAbilityPanel::HandleSlotHover);
		DefaultSlots[i]->SetHotkeyLabel(FText::FromString(DefaultSlotHotkeys[i]));
	}

	SpellbookButton->OnClicked.AddDynamic(this, &UAbilityPanel::OnSpellbookButtonClicked);

	// Bind to Spellbook popup via HUD
	UUnitSpellbookPopup* SpellbookPopup = OwningHUD->GetSpellbookPopup();
	checkf(SpellbookPopup, TEXT("SpellbookPopup not found in AbilityPanel"));
	SpellbookPopup->OnAbilitySelected.AddDynamic(this, &UAbilityPanel::ForwardSelection);

	// Create active ability slots
	ActiveAbilitySlots.Reserve(MAX_ACTIVE_ABILITY_SLOTS);
	for (int32 i = 0; i < MAX_ACTIVE_ABILITY_SLOTS; ++i)
	{
		UActiveAbilitySlot* AASlot = CreateWidget<UActiveAbilitySlot>(this, ActiveAbilitySlotClass);
		checkf(AASlot, TEXT("Failed to create ActiveAbilitySlot %d"), i);

		ActiveAbilitySlotsContainer->AddChild(AASlot);
		AASlot->OnAbilitySelected.AddDynamic(this, &UAbilityPanel::ForwardSelection);
		AASlot->OnHoverChanged.AddDynamic(this, &UAbilityPanel::HandleSlotHover);
		AASlot->SetHotkeyLabel(FText::FromString(OptionalSlotHotkeys[i]));
		ActiveAbilitySlots.Add(AASlot);
	}
	TurnSubsystem->OnTurnStart.AddDynamic(this, &UAbilityPanel::OnTurnStarted);
	if (AUnit* InitFrom = TurnSubsystem->GetCurrentUnit())
	{
		OnTurnStarted(InitFrom);
	}
}

void UAbilityPanel::NativeDestruct()
{
	// Unbind from TurnSubsystem
	TurnSubsystem->OnTurnStart.RemoveDynamic(this, &UAbilityPanel::OnTurnStarted);
	UnbindFromInventory();

	for (UActiveAbilitySlot* DefaultSlot : GetDefaultSlots())
	{
		DefaultSlot->OnAbilitySelected.RemoveDynamic(this, &UAbilityPanel::ForwardSelection);
		DefaultSlot->OnHoverChanged.RemoveDynamic(this, &UAbilityPanel::HandleSlotHover);
	}
	SpellbookButton->OnClicked.RemoveDynamic(this, &UAbilityPanel::OnSpellbookButtonClicked);

	// Unbind from active ability slots
	for (UActiveAbilitySlot* AASlot : ActiveAbilitySlots)
	{
		AASlot->OnAbilitySelected.RemoveDynamic(this, &UAbilityPanel::ForwardSelection);
		AASlot->OnHoverChanged.RemoveDynamic(this, &UAbilityPanel::HandleSlotHover);
	}

	// Unbind from spellbook popup
	UUnitSpellbookPopup* SpellbookPopup = OwningHUD->GetSpellbookPopup();
	SpellbookPopup->OnAbilitySelected.RemoveDynamic(this, &UAbilityPanel::ForwardSelection);

	Super::NativeDestruct();
}

void UAbilityPanel::Clear()
{
	for (UActiveAbilitySlot* DefaultSlot : GetDefaultSlots())
	{
		DefaultSlot->Clean();
	}

	// Clear active ability slots
	for (UActiveAbilitySlot* AASlot : ActiveAbilitySlots)
	{
		AASlot->Clean();
	}

	SpellbookSpellSlot->Clear();
	SpellbookSpellSlot->SetVisibility(ESlateVisibility::Collapsed);
	SpellbookContainer->SetVisibility(ESlateVisibility::Collapsed);
	OptionalAbilitiesContainer->SetVisibility(ESlateVisibility::Collapsed);
	TipPanel->Clear();

	// Reset state
	UnbindFromInventory();
	CurrentUnit = nullptr;
}

void UAbilityPanel::UnbindFromInventory()
{
	// No unit is shown between player turns.
	if (CurrentUnit)
	{
		CurrentUnit->GetAbilityInventory()->OnActiveAbilityChanged.RemoveDynamic(this, &UAbilityPanel::SelectAbility);
	}
}

void UAbilityPanel::OnTurnStarted(AUnit* Unit)
{
	if (!Unit)
	{
		Clear();
		return;
	}

	// Check if unit belongs to player's team
	if (IsPlayerUnit(Unit))
	{
		SetUnit(Unit);
	}
	else
	{
		Clear();
	}
}

void UAbilityPanel::SetUnit(AUnit* Unit)
{
	Clear();

	if (!Unit)
	{
		return;
	}

	CurrentUnit = Unit;

	UAbilityInventoryComponent* Inventory = Unit->GetAbilityInventory();
	checkf(Inventory, TEXT("Unit has no AbilityInventoryComponent"));

	SetDefaultAbilities(Inventory);

	// Populate active ability slots
	PopulateActiveAbilitySlots(Unit);

	SpellbookContainer->SetVisibility(Inventory->IsSpellbookAvailable() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);

	Inventory->OnActiveAbilityChanged.AddUniqueDynamic(this, &UAbilityPanel::SelectAbility);
	FitTipToSlots();
	SelectAbility(Inventory->GetCurrentActiveAbility());
}

void UAbilityPanel::PopulateActiveAbilitySlots(AUnit* Unit)
{
	UAbilityInventoryComponent* Inventory = Unit->GetAbilityInventory();
	TArray<UUnitAbility*> AvailableAbilities = Inventory->GetAvailableActiveAbilities();

	// Limit to MAX_ACTIVE_ABILITY_SLOTS
	if (AvailableAbilities.Num() > MAX_ACTIVE_ABILITY_SLOTS)
	{
		UE_LOG(LogTemp, Warning, TEXT("AbilityPanel: Unit has %d available active abilities, but only %d slots available. Showing first %d."),
			AvailableAbilities.Num(), MAX_ACTIVE_ABILITY_SLOTS, MAX_ACTIVE_ABILITY_SLOTS);
	}

	// Set abilities to slots
	int32 SlotIndex = 0;
	for (int32 i = 0; i < FMath::Min(AvailableAbilities.Num(), MAX_ACTIVE_ABILITY_SLOTS); ++i)
	{
		if (AvailableAbilities[i])
		{
			ActiveAbilitySlots[SlotIndex]->SetAbility(AvailableAbilities[i]);
			++SlotIndex;
		}
	}

	// Clean remaining slots
	for (int32 i = SlotIndex; i < MAX_ACTIVE_ABILITY_SLOTS; ++i)
	{
		ActiveAbilitySlots[i]->Clean();
	}

	OptionalAbilitiesContainer->SetVisibility(SlotIndex > 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
}

void UAbilityPanel::SetDefaultAbilities(UAbilityInventoryComponent* Inventory)
{
	AttackSlot->SetAbility(Inventory->GetDefaultAbility(EDefaultAbilitySlot::Attack));
	MoveSlot->SetAbility(Inventory->GetDefaultAbility(EDefaultAbilitySlot::Move));
	WaitSlot->SetAbility(Inventory->GetDefaultAbility(EDefaultAbilitySlot::Wait));
	DefendSlot->SetAbility(Inventory->GetDefaultAbility(EDefaultAbilitySlot::Defend));
	FleeSlot->SetAbility(Inventory->GetDefaultAbility(EDefaultAbilitySlot::Flee));
}

TArray<UActiveAbilitySlot*> UAbilityPanel::GetDefaultSlots() const
{
	return {AttackSlot, MoveSlot, WaitSlot, DefendSlot, FleeSlot};
}

void UAbilityPanel::SelectAbility(UUnitAbility* Ability)
{
	if (!Ability)
	{
		return;
	}

	checkf(CurrentUnit, TEXT("SelectAbility called without a current unit"));

	DeselectAllSlots();

	for (UActiveAbilitySlot* DefaultSlot : GetDefaultSlots())
	{
		if (DefaultSlot->HasAbility(Ability))
		{
			DefaultSlot->Select();
		}
	}

	for (UActiveAbilitySlot* AASlot : ActiveAbilitySlots)
	{
		if (AASlot->HasAbility(Ability))
		{
			AASlot->Select();
		}
	}

	if (CurrentUnit->GetAbilityInventory()->GetSpellbookAbilities().Contains(Ability))
	{
		SpellbookSpellSlot->SetupFromAbility(Ability);
		SpellbookSpellSlot->SetVisibility(ESlateVisibility::Visible);
	}

	TipPanel->ShowAbility(Ability);
}

void UAbilityPanel::DeselectAllSlots()
{
	for (UActiveAbilitySlot* DefaultSlot : GetDefaultSlots())
	{
		DefaultSlot->Deselect();
	}

	// Deselect all active ability slots
	for (UActiveAbilitySlot* AASlot : ActiveAbilitySlots)
	{
		AASlot->Deselect();
	}
}

void UAbilityPanel::OnSpellbookButtonClicked()
{
	checkf(CurrentUnit, TEXT("Spellbook clicked without a current unit"));
	OwningHUD->ShowSpellbookPopup(CurrentUnit);
}

void UAbilityPanel::HandleSlotHover(UUnitAbility* Ability)
{
	if (Ability)
	{
		TipPanel->ShowAbility(Ability);
		return;
	}

	if (!CurrentUnit)
	{
		return;
	}

	if (const UUnitAbility* Equipped = CurrentUnit->GetAbilityInventory()->GetCurrentActiveAbility())
	{
		TipPanel->ShowAbility(Equipped);
	}
	else
	{
		TipPanel->Clear();
	}
}

void UAbilityPanel::FitTipToSlots()
{
	MainRow->ForceLayoutPrepass();
	TipBox->SetWidthOverride(MainRow->GetDesiredSize().X);
}

void UAbilityPanel::ForwardSelection(UUnitAbility* Ability)
{
	OnAbilitySelected.Broadcast(Ability);
}

bool UAbilityPanel::IsPlayerUnit(AUnit* Unit) const
{
	if (!Unit)
	{
		return false;
	}

	// Use GridMetadata directly - contract guarantees GetPlayerTeam returns valid data
	UBattleTeam* PlayerTeam = GridSubsystem->GetPlayerTeam();
	ETeamSide PlayerTeamSide = PlayerTeam->GetTeamSide();
	ETeamSide UnitTeamSide = Unit->GetTeamSide();

	return UnitTeamSide == PlayerTeamSide;
}
