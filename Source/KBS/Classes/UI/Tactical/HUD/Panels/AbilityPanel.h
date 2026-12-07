#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "UI/Tactical/HUD/HudRequests.h"
#include "AbilityPanel.generated.h"

class UAbilityViewModel;
class UActiveAbilitySlot;
class UActiveAbilitySlotSnapshot;
class UAbilityTipPanel;
class UBattleViewModel;
class UUnitViewModel;
class UHorizontalBox;
class UButton;
class UWidget;
class USizeBox;
struct FTacticalHudContext;

// Abilities of the current unit while it is the player's: fixed default slots, the optional ability row,
// the spellbook shortcut and the tip card of the equipped (or hovered) ability.
// Optional row is collapsed when empty, spellbook block when the unit has no spellbook.
UCLASS(Blueprintable)
class KBS_API UAbilityPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	// A click only requests a switch; the highlight moves when the unit actually equips
	FOnAbilityRequested OnAbilityRequested;
	FOnSpellbookRequested OnSpellbookRequested;

	void Init(const FTacticalHudContext& Context);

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

	// Shows the unit's last spell equipped from the spellbook; collapsed until one is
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
	void OnSpellbookButtonClicked();

	void HandleCurrentUnitChanged();
	void HandleOptionalAbilitiesChanged();
	void HandleSpellbookChanged();
	void HandleEquippedAbilityChanged();
	void HandleLastSpellChanged();

	void ForwardRequest(UAbilityViewModel* Ability);
	// Hovered ability previews in the tip; nullptr (hover left) restores the equipped ability
	void HandleSlotHover(UAbilityViewModel* Ability);
	void ShowEquippedInTip();

	void FitTipToSlots();
	void ShowNoUnit();
	void BindSlot(UActiveAbilitySlot* AbilitySlot);
	TArray<UActiveAbilitySlot*> GetDefaultSlots() const;

	UPROPERTY(Transient)
	TObjectPtr<UBattleViewModel> Battle = nullptr;

	// The player's current unit; null while an enemy acts
	UPROPERTY(Transient)
	TObjectPtr<UUnitViewModel> ShownUnit = nullptr;

	// Optional ability slots (max 5, created in Init)
	UPROPERTY(Transient)
	TArray<TObjectPtr<UActiveAbilitySlot>> ActiveAbilitySlots;

	FViewModelBindings BattleBindings;
	FViewModelBindings UnitBindings;

	static constexpr int32 MAX_ACTIVE_ABILITY_SLOTS = 5;
};
