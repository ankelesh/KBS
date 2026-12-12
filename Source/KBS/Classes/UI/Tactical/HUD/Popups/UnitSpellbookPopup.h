#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/Widgets/WidgetSlotPool.h"
#include "UI/Tactical/HUD/HudRequests.h"
#include "UnitSpellbookPopup.generated.h"

class UAbilityViewModel;
class UTacticalHudTheme;
class UImage;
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
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FSpellbookPopupOnCloseRequired OnCloseRequired;

	// An ability was chosen; the popup asks to close right after
	FOnAbilityRequested OnAbilityRequested;

	void SetStyle(const UTacticalHudTheme* Theme);

	// Regenerates the slots from the unit's current spellbook
	void SetupFromUnit(const UUnitViewModel* Unit);

	// Hides the slots and releases their ability bindings
	UFUNCTION(BlueprintCallable, Category = "Spellbook Popup")
	void Clear();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Background;

	// Slots are placed row-major, Columns per row
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UUniformGridPanel> AbilityGrid;

	// Describes the hovered ability; hidden while nothing is hovered
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UAbilityTipPanel> TipPanel;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> CloseButton;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UActiveAbilitySlot> AbilitySlotClass;

	// Slots created up front; the pool grows past it on demand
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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI Settings")
	FText DefaultTitleText = NSLOCTEXT("KBS", "SpellbookTitle", "Spellbook");

private:
	// Pooled slots are prefilled before SetStyle, so they are styled when filled
	UPROPERTY(Transient)
	TObjectPtr<const UTacticalHudTheme> HudTheme = nullptr;

	void PopulateAbilities(const UUnitViewModel* Unit);

	UFUNCTION()
	void OnCloseButtonClicked();

	void OnAbilitySlotClicked(UAbilityViewModel* Ability);

	// Ability is nullptr when the pointer leaves the slot
	void OnAbilitySlotHovered(UAbilityViewModel* Ability);

	// Built in NativeConstruct, released in NativeDestruct; slot N sits in grid cell N
	UPROPERTY(Transient)
	FWidgetSlotPool AbilitySlots;
};
