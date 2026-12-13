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
class UTacticalHudTheme;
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

	// Behaviour and texts of the HUD bricks
	UHudVisualDefinition* GetHudVisual() const
	{
		checkf(HudVisual, TEXT("HudVisual is not set in HUD Blueprint"));
		return HudVisual;
	}

	// Common look of the HUD bricks
	const UTacticalHudTheme* GetHudTheme() const;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	TObjectPtr<UHudVisualDefinition> HudVisual;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(EditDefaultsOnly, Category = "Popups")
	TSubclassOf<UBattleResultPopup> BattleResultPopupClass;

	virtual bool CanOpenMenu() const override { return !ActivePopup; }
	// One modal popup at a time: the blocker covers whatever could open a second one
	virtual void ShowPopup(UUserWidget* PopupWidget) override;
	// Releases the blocker and input only when PopupWidget is the active popup
	virtual void HidePopup(UUserWidget* PopupWidget) override;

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

	UPROPERTY(Transient)
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTacHudViewModelSubsystem> ViewModels = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ActivePopup = nullptr;

	// Lives in the viewport, not in the HUD tree; removed in NativeDestruct
	UPROPERTY(Transient)
	TObjectPtr<UBattleResultPopup> BattleResultPopup = nullptr;

	FViewModelBindings BattleBindings;
};
