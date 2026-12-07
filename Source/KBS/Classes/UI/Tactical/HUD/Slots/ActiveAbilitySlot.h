#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Tactical/HUD/Slots/IconTypes.h"
#include "ActiveAbilitySlot.generated.h"

struct FAbilityDisplayData;
class UUnitAbility;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FActiveAbilitySlotOnAbilitySelected, UUnitAbility*, Ability);
// Ability is the bound ability on hover start, nullptr when the pointer leaves
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FActiveAbilitySlotOnHoverChanged, UUnitAbility*, Ability);

// State-displaying representation of UnitAbilityInstance, clickable brick for larger panels
// States: Enabled (available, clickable), Disabled (visible, greyed out), Hidden (collapsed)
UCLASS(Blueprintable)
class KBS_API UActiveAbilitySlot : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FActiveAbilitySlotOnAbilitySelected OnAbilitySelected;

	UPROPERTY(BlueprintAssignable, Category = "Events")
	FActiveAbilitySlotOnHoverChanged OnHoverChanged;

	// Replace current ability (unbinds old, binds new, checks CanExecute for initial state)
	void SetAbility(UUnitAbility* NewAbility);

	// Bind to ability without replacing display state
	void BindToAbility(UUnitAbility* Ability);

	// Reset widget to clean state for pooling/reuse (unbinds, hides, clears data)
	void Clean();

	// State transitions
	void Select();   // Enabled → Selected
	void Deselect(); // Selected → Enabled
	void Enable();   // Disabled → Enabled
	void Disable();  // Enabled/Selected → Disabled
	void Hide();     // Any → Hidden
	void Expand() {bExpandedView = true;}
	void Collapse() {bExpandedView = false;}

	// Side of the square icon area; the name (expanded view) is laid out below it
	void SetIconSize(float Size);

	bool HasAbility(UUnitAbility* Ability) const;

	// Display-only key hint; an empty label hides it, as does HotkeyText being absent from the layout
	void SetHotkeyLabel(const FText& Label);
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// UI Components
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class USizeBox* SizeBox;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class USizeBox* IconBox;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UBorder* SelectionBorder;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UImage* AbilityIcon;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* Charges;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UButton* SlotButton;

	// Optional — when present and bExpandedView is true, displays ability name below icon
	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	class UTextBlock* AbilityNameText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	class UTextBlock* HotkeyText;

	// Shows ability name if AbilityNameText widget exists; false by default for compact slots
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Display")
	bool bExpandedView = false;

	UPROPERTY(BlueprintReadWrite)
	FLinearColor SelectedColor;
		
	UPROPERTY(BlueprintReadWrite)
	FLinearColor DefaultColor;

	UPROPERTY(BlueprintReadOnly)
	EAbilitySlotState CurrentState = EAbilitySlotState::Hidden;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UUnitAbility> BoundAbility = nullptr;

private:
	UFUNCTION()
	void OnSlotButtonClicked(); // Broadcasts OnAbilitySelected

	UFUNCTION()
	void OnSlotButtonHovered();

	UFUNCTION()
	void OnSlotButtonUnhovered();

	UFUNCTION()
	void OnAbilityAvailabilityChanged(const UUnitAbility* Ability, bool bAvailable);

	UFUNCTION()
	void OnAbilityUsed(int32 UsesLeft, bool bAvailable);

	void UpdateChargesDisplay(); // Shows uses if Ability->HasExplicitUses() is true
	void UpdateNameDisplay();   // Shows ability name if bExpandedView && AbilityNameText

	// Visual state application - C++ handles essential state, calls BP hooks for styling
	void ApplySelectedVisuals();
	void ApplyEnabledVisuals();
	void ApplyDisabledVisuals();
	void ApplyHiddenVisuals();

public:
	// Blueprint hooks for custom visual styling (empty by default, override to add styling)
	UFUNCTION(BlueprintImplementableEvent, Category = "Ability Slot|Visuals")
	void BP_OnApplySelectedVisuals();

	UFUNCTION(BlueprintImplementableEvent, Category = "Ability Slot|Visuals")
	void BP_OnApplyEnabledVisuals();

	UFUNCTION(BlueprintImplementableEvent, Category = "Ability Slot|Visuals")
	void BP_OnApplyDisabledVisuals();

	UFUNCTION(BlueprintImplementableEvent, Category = "Ability Slot|Visuals")
	void BP_OnApplyHiddenVisuals();
};
