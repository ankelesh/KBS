#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Tactical/HUD/Slots/IconTypes.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "ActiveAbilitySlot.generated.h"

class UAbilityViewModel;
struct FAbilitySlotStyle;

DECLARE_MULTICAST_DELEGATE_OneParam(FActiveAbilitySlotOnClicked, UAbilityViewModel*);
// Ability is the shown ability on hover start, nullptr when the pointer leaves
DECLARE_MULTICAST_DELEGATE_OneParam(FActiveAbilitySlotOnHoverChanged, UAbilityViewModel*);

// Shared by the slot and its snapshot
inline FText FormatAbilityUses(const int32 Remaining, const int32 Maximum)
{
	return FText::Format(NSLOCTEXT("KBS", "AbilityUses", "{0}/{1}"), Remaining, Maximum);
}

// Clickable brick of one active ability, state follows its ViewModel:
// Hidden (no ability), Disabled (unavailable), Selected (equipped), Enabled
UCLASS(Blueprintable)
class KBS_API UActiveAbilitySlot : public UUserWidget
{
	GENERATED_BODY()

public:
	FActiveAbilitySlotOnClicked OnClicked;
	FActiveAbilitySlotOnHoverChanged OnHoverChanged;

	// Must precede SetAbility with an ability
	void SetStyle(const FAbilitySlotStyle& Style);

	// Null hides the slot
	void SetAbility(UAbilityViewModel* NewAbility);

	void Expand() {bExpandedView = true;}
	void Collapse() {bExpandedView = false;}

	// Side of the square icon area; the name (expanded view) is laid out below it
	void SetIconSize(float Size);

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

	// Selection frame colours from the theme, applied to SelectionBorder by the Blueprint
	UPROPERTY(BlueprintReadWrite)
	FLinearColor SelectedColor;

	UPROPERTY(BlueprintReadWrite)
	FLinearColor DefaultColor;

	UPROPERTY(BlueprintReadOnly)
	EAbilitySlotState CurrentState = EAbilitySlotState::Hidden;


private:
	UFUNCTION()
	void OnSlotButtonClicked(); // Broadcasts OnClicked

	UFUNCTION()
	void OnSlotButtonHovered();

	UFUNCTION()
	void OnSlotButtonUnhovered();

	void HandleStateChanged();
	void HandleUsesChanged();
	void UpdateNameDisplay(); // Shows ability name if bExpandedView && AbilityNameText
	void ApplyState(EAbilitySlotState NewState);

	// Visual state application - C++ handles essential state, calls BP hooks for styling
	void ApplySelectedVisuals();
	void ApplyEnabledVisuals();
	void ApplyDisabledVisuals();
	void ApplyHiddenVisuals();

	UPROPERTY(Transient)
	TObjectPtr<UAbilityViewModel> Ability = nullptr;

	FViewModelBindings Bindings;

	bool bStyled = false;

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
