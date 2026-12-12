#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/Widgets/WidgetSlotPool.h"
#include "UnitDetailsPopup.generated.h"

class UUnitViewModel;
class UBorder;
class UWidget;
class UButton;
class UImage;
class UStatlineWidget;
class UArmourRowWidget;
class UHudVisualDefinition;
class UTacticalHudTheme;
class UTextBlock;
class UVerticalBox;
class UHorizontalBox;
class UActiveAbilitySlotSnapshot;
class UPassiveAbilitySlot;
class UBattleEffectSlotSnapshot;
class UWeaponSlot;



DECLARE_DYNAMIC_MULTICAST_DELEGATE(FUnitDetailsPopupOnCloseRequired);

// Modal popup displaying comprehensive unit information
// Hidden by default, shows portrait, stats, weapons, abilities, and effects
// A snapshot of the unit ViewModel taken on open; slots are pooled and reused
UCLASS(Blueprintable)
class KBS_API UUnitDetailsPopup : public UUserWidget
{
	GENERATED_BODY()

public:
	// Event fired when popup should close (e.g., right-click)
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FUnitDetailsPopupOnCloseRequired OnCloseRequired;

	void SetupFromUnit(const UUnitViewModel* Unit);

	// Clear popup and reset to empty state (hides used slots, doesn't destroy them)
	void Clear();

	// Common look of the HUD bricks; called by the HUD right after construction
	void SetStyle(const UTacticalHudTheme* Theme, const UHudVisualDefinition* Visual);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UButton* CloseButton;

	// Level and experience; collapsed until units have progression
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UWidget> ProgressionContainer;

	// UI Components - Portrait
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UImage* PortraitImage;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UTextBlock* UnitNameText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UTextBlock* UnitDescription;

	// UI Components - Stats
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UTextBlock* CurrentHealthText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UTextBlock* MaxHealthText;

	// Shared HUD bricks, styled from the HUD visual definition
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UStatlineWidget> Statline;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UArmourRowWidget> ArmourRow;

	// Card behind the popup; coloured from the HUD visual definition
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UBorder> Card;

	// UI Components - Weapon Containers
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UVerticalBox* WeaponList;

	// UI Components - Ability Containers
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UHorizontalBox* ActiveAbilityList;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UHorizontalBox* PassiveAbilityList;

	// UI Components - Effect Container
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UHorizontalBox* EffectList;

	// Widget Classes for dynamic spawning
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UWeaponSlot> WeaponSlotClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UActiveAbilitySlotSnapshot> ActiveAbilitySlotClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UPassiveAbilitySlot> PassiveAbilitySlotClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UBattleEffectSlotSnapshot> BattleEffectSlotClass;

	// Initial pool sizes (pre-allocated on construct)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pool Settings")
	int32 InitialWeaponSlots = 2;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pool Settings")
	int32 InitialActiveAbilitySlots = 4;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pool Settings")
	int32 InitialPassiveAbilitySlots = 5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pool Settings")
	int32 InitialEffectSlots = 5;

private:
	UFUNCTION()
	void HandleCloseClicked();

	// Built in NativeConstruct, released in NativeDestruct (the HUD may be constructed again)
	UPROPERTY(Transient)
	FWidgetSlotPool WeaponSlots;

	UPROPERTY(Transient)
	FWidgetSlotPool ActiveAbilitySlots;

	UPROPERTY(Transient)
	FWidgetSlotPool PassiveAbilitySlots;

	UPROPERTY(Transient)
	FWidgetSlotPool EffectSlots;

	UPROPERTY(Transient)
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	// Pooled slots are prefilled before SetStyle, so they are styled when filled
	UPROPERTY(Transient)
	TObjectPtr<const UTacticalHudTheme> HudTheme = nullptr;
};
