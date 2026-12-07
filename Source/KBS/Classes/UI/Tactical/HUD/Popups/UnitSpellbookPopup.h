#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Tactical/HUD/HudRequests.h"
#include "UnitSpellbookPopup.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogKBSUI, Log, All);

class UAbilityViewModel;
class UActiveAbilitySlot;
class UAbilityTipPanel;
class UUnitViewModel;
class UButton;
class UTextBlock;
class UUniformGridPanel;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSpellbookPopupOnCloseRequired);

// Modal popup displaying the spellbook of a unit ViewModel
// Abilities are laid out row by row in a fixed-column grid, slots show icon and name;
// hovering a slot previews its description in the tip panel.
// Closes on ability selection, quit button click or right click
UCLASS(Blueprintable)
class KBS_API UUnitSpellbookPopup : public UUserWidget
{
	GENERATED_BODY()

public:
	// Event fired when popup should close (quit button or ability selected)
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FSpellbookPopupOnCloseRequired OnCloseRequired;

	// An ability was chosen; the popup asks to close right after
	FOnAbilityRequested OnAbilityRequested;

	// Regenerates the slots from the unit's current spellbook
	void SetupFromUnit(const UUnitViewModel* Unit);

	// Clear popup and reset to empty state (hides slots, doesn't destroy them)
	UFUNCTION(BlueprintCallable, Category = "Spellbook Popup")
	void Clear();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// UI Components
	// Slots are placed row-major, Columns per row
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UUniformGridPanel> AbilityGrid;

	// Describes the hovered ability; hidden while nothing is hovered
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UAbilityTipPanel> TipPanel;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UTextBlock* TitleText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UButton* CloseButton;

	// Widget Classes
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UActiveAbilitySlot> AbilitySlotClass;

	// Pool Settings (reserves 10 slots, expands if needed)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pool Settings")
	int32 InitialAbilitySlots = 10;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI Settings", meta=(ClampMin="1"))
	int32 Columns = 4;

	// Side of each ability icon in pixels
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI Settings", meta=(ClampMin="16"))
	float AbilityIconSize = 96.f;

	// Padding applied around each ability slot in the grid
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI Settings")
	FMargin AbilitySlotPadding = FMargin(6.f);

	// Default title text
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI Settings")
	FText DefaultTitleText = FText::FromString(TEXT("Spellbook"));

private:
	void InitializePools();
	// NativeConstruct refills the pool, so a re-constructed popup starts from an empty one
	void ReleasePools();
	void PopulateAbilities(const UUnitViewModel* Unit);
	void ResetAbilitySlots();

	UActiveAbilitySlot* GetOrCreateAbilitySlot();
	UActiveAbilitySlot* CreateAbilitySlot();

	UFUNCTION()
	void OnCloseButtonClicked();

	void OnAbilitySlotClicked(UAbilityViewModel* Ability);

	// Ability is nullptr when the pointer leaves the slot
	void OnAbilitySlotHovered(UAbilityViewModel* Ability);

	// Grows as needed while constructed; emptied in NativeDestruct
	UPROPERTY(Transient)
	TArray<TObjectPtr<UActiveAbilitySlot>> AbilitySlotPool;

	int32 AbilitySlotsInUse = 0;

	// Multiclick protection
	bool bIsProcessingClick = false;
};
