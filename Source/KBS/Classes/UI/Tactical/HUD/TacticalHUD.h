#pragma once
#include "UI/Common/HUD/KbsHUD.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "TacticalHUD.generated.h"

class UUnitDetailsPopup;
class UUnitSpellbookPopup;
class UTurnQueuePanel;
class UTeamPanel;
class UCurrentUnitPanel;
class UHoveredUnitPanel;
class UAbilityPanel;
class UCombatLogPanel;
class UActionHistoryPanel;
class UUnitChargePanel;
class UWidget;
class UAbilityViewModel;
class UBattleViewModel;
class UTacTurnSubsystem;
class UBattleResultPopup;
class UHudVisualDefinition;
class UTacHudViewModelSubsystem;
class UUnitViewModel;

UCLASS(Blueprintable)
class KBS_API UTacticalHUD : public UKbsHUD
{
	GENERATED_BODY()

public:
	// Hide unit details popup
	UFUNCTION(BlueprintCallable, Category = "Tactical HUD")
	void HideUnitDetailsPopup();

	// Hide spellbook popup
	UFUNCTION(BlueprintCallable, Category = "Tactical HUD")
	void HideSpellbookPopup();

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

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UActionHistoryPanel> ActionHistoryPanel;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UUnitChargePanel> ChargePanel;

private:
	void HandleBattleResultChanged();

	UFUNCTION()
	void OnUnitDetailsPopupCloseRequested();

	UFUNCTION()
	void OnSpellbookPopupCloseRequested();

	void HandleAbilityRequested(UAbilityViewModel* Ability);
	void ShowSpellbookPopup(UUnitViewModel* Unit);
	void ShowUnitDetailsPopup(UUnitViewModel* Unit);

	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UTacHudViewModelSubsystem> ViewModels = nullptr;

	FViewModelBindings BattleBindings;
};
