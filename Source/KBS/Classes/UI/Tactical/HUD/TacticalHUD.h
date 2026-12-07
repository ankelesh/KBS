#pragma once
#include "UI/Common/HUD/KbsHUD.h"
#include "TacticalHUD.generated.h"

class UUnitDetailsPopup;
class UUnitSpellbookPopup;
class UTurnQueuePanel;
class UTeamPanel;
class UCurrentUnitPanel;
class UHoveredUnitPanel;
class UAbilityPanel;
class UCombatLogPanel;
class UWidget;
class AUnit;
class UUnitAbility;
class UTacTurnSubsystem;
class UBattleResultPopup;
class UBattleTeam;
class UHudVisualDefinition;
class UTacHudViewModelSubsystem;
class UUnitViewModel;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSpellbookAbilitySelected, UUnitAbility*, Ability);

UCLASS(Blueprintable)
class KBS_API UTacticalHUD : public UKbsHUD
{
	GENERATED_BODY()

public:
	// Event fired when an ability is selected from the spellbook (for linking to AbilityPanel)
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnSpellbookAbilitySelected OnSpellbookAbilitySelected;

	// Show unit details popup modally
	UFUNCTION(BlueprintCallable, Category = "Tactical HUD")
	void ShowUnitDetailsPopup(AUnit* Unit);

	// Hide unit details popup
	UFUNCTION(BlueprintCallable, Category = "Tactical HUD")
	void HideUnitDetailsPopup();

	// Show spellbook popup modally
	UFUNCTION(BlueprintCallable, Category = "Tactical HUD")
	void ShowSpellbookPopup(AUnit* Unit);

	// Hide spellbook popup
	UFUNCTION(BlueprintCallable, Category = "Tactical HUD")
	void HideSpellbookPopup();

	// Get spellbook popup instance (for direct event binding)
	UFUNCTION(BlueprintPure, Category = "Tactical HUD")
	UUnitSpellbookPopup* GetSpellbookPopup() const { return SpellbookPopup; }

	UFUNCTION(BlueprintCallable, Category = "Tactical HUD")
	void SetHoveredUnit(AUnit* Unit);

	UFUNCTION(BlueprintCallable, Category = "Tactical HUD")
	void ClearHoveredUnit();

	// Common look of the HUD bricks
	UHudVisualDefinition* GetHudVisual() const
	{
		checkf(HudVisual, TEXT("HudVisual is not set in HUD Blueprint"));
		return HudVisual;
	}

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	TObjectPtr<UHudVisualDefinition> HudVisual;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(EditDefaultsOnly, Category = "Popups")
	TSubclassOf<UBattleResultPopup> BattleResultPopupClass;

	// Generic popup management with input locking
	void ShowPopup(UUserWidget* PopupWidget);
	void HidePopup(UUserWidget* PopupWidget);

	// Full-screen, hit-testable layer between the panels and the popups
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UWidget> ModalBlocker;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UUnitDetailsPopup> UnitDetailsPopup;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UUnitSpellbookPopup> SpellbookPopup;

	// Panel widgets bound from designer
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTurnQueuePanel> TurnQueuePanel;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTeamPanel> TeamPanel;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCurrentUnitPanel> CurrentUnitPanel;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UHoveredUnitPanel> HoveredUnitPanel;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UAbilityPanel> AbilityPanel;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UCombatLogPanel> CombatLogPanel;

private:
	UFUNCTION()
	void HandleBattleEnd(UBattleTeam* WinnerTeam);

	UFUNCTION()
	void OnUnitDetailsPopupCloseRequested();

	UFUNCTION()
	void OnSpellbookPopupCloseRequested();

	UFUNCTION()
	void HandleSpellbookAbilitySelected(UUnitAbility* Ability);

	UFUNCTION()
	void HandleAbilityPanelAbilitySelected(UUnitAbility* Ability);

	void HandleUnitDetailsRequested(UUnitViewModel* Unit);

	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UTacHudViewModelSubsystem> ViewModels = nullptr;
};
