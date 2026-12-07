#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AbilityPanel.generated.h"

class AUnit;
class UActiveAbilitySlot;
class UActiveAbilitySlotSnapshot;
class UAbilityTipPanel;
class UUnitAbility;
class UTacTurnSubsystem;
class UTacGridSubsystem;
class UTacticalHUD;
class UUnitSpellbookPopup;
class UAbilityInventoryComponent;
class UHorizontalBox;
class UButton;
class UWidget;
class USizeBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAbilityPanelOnAbilitySelected, UUnitAbility*, Ability);

// Master panel wrapping AbilityInventory - owns the fixed default slots, the optional ability row,
// the spellbook shortcut and the tip card of the selected ability.
// Listens to OnTurnStart, reinitializes for player units, clears for non-player units.
// Optional row is collapsed when empty, spellbook block when the unit has no spellbook.
UCLASS(Blueprintable)
class KBS_API UAbilityPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	// Event fired when any ability is selected (from default panel, active slots, or spellbook)
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FAbilityPanelOnAbilitySelected OnAbilitySelected;

	// Clean all child widgets and reset state
	UFUNCTION(BlueprintCallable, Category = "Ability Panel")
	void Clear();

	UFUNCTION(BlueprintCallable, Category = "Ability Panel")
	void SelectAbility(UUnitAbility* Ability);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// UI Components - must be bound in BP
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UActiveAbilitySlot> AttackSlot;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UActiveAbilitySlot> MoveSlot;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UActiveAbilitySlot> WaitSlot;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UActiveAbilitySlot> DefendSlot;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UActiveAbilitySlot> FleeSlot;

	// Wraps the optional row; collapsed when the unit has no optional abilities
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UWidget> OptionalAbilitiesContainer;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UHorizontalBox> ActiveAbilitySlotsContainer;

	// Wraps SpellbookButton and SpellbookSpellSlot; collapsed when the unit has no spellbook
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UWidget> SpellbookContainer;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> SpellbookButton;

	// Shows the last spell equipped from the spellbook; collapsed until one is
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UActiveAbilitySlotSnapshot> SpellbookSpellSlot;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UAbilityTipPanel> TipPanel;

	// Width of the tip follows MainRow, so the tip is as wide as the slots (plus spellbook when present)
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<USizeBox> TipBox;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UWidget> MainRow;

	// Widget classes for dynamic creation
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UActiveAbilitySlot> ActiveAbilitySlotClass;

private:
	UFUNCTION()
	void OnTurnStarted(AUnit* Unit);

	// A click only requests a switch; the highlight moves when the inventory actually equips.
	UFUNCTION()
	void ForwardSelection(UUnitAbility* Ability);

	UFUNCTION()
	void OnSpellbookButtonClicked();

	// Hovered ability previews in the tip; nullptr (hover left) restores the equipped ability
	UFUNCTION()
	void HandleSlotHover(UUnitAbility* Ability);

	void FitTipToSlots();

	void SetUnit(AUnit* Unit);
	void UnbindFromInventory();
	void PopulateActiveAbilitySlots(AUnit* Unit);
	void DeselectAllSlots();
	void SetDefaultAbilities(UAbilityInventoryComponent* Inventory);
	TArray<UActiveAbilitySlot*> GetDefaultSlots() const;
	bool IsPlayerUnit(AUnit* Unit) const;

	// Cached subsystems and services
	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UTacGridSubsystem> GridSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UTacticalHUD> OwningHUD = nullptr;

	// Cached optional ability slots (max 5, created once)
	UPROPERTY()
	TArray<TObjectPtr<UActiveAbilitySlot>> ActiveAbilitySlots;

	// Current unit being displayed
	UPROPERTY()
	TObjectPtr<AUnit> CurrentUnit = nullptr;

	static constexpr int32 MAX_ACTIVE_ABILITY_SLOTS = 5;
};
