#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTypes/TeamConstants.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "UI/Tactical/HUD/HudRequests.h"
#include "TeamPanel.generated.h"

class UTeamTable;
class UBattleViewModel;
class UTacHudViewModelSubsystem;
class UUnitViewModel;
class UHudVisualDefinition;
class UBorder;
class UWidgetSwitcher;
class UCheckBox;
class UTextBlock;
struct FTacticalHudContext;

// Shows one team at a time. Two mutually exclusive toggle buttons pick the enemy or the ally team;
// their captions come from the HUD visual definition. When the acting side changes, the panel shows the team opposing it;
// within a side's turns the player's toggle holds.
UCLASS(Blueprintable)
class KBS_API UTeamPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnUnitDetailsRequested OnUnitDetailsRequested;

	void Init(const FTacticalHudContext& Context);

	UFUNCTION(BlueprintCallable, Category = "Team Panel")
	void ShowPlayerTeam();

	UFUNCTION(BlueprintCallable, Category = "Team Panel")
	void ShowAITeam();

	UFUNCTION(BlueprintCallable, Category = "Team Panel")
	void ShowAttackerTeam();

	UFUNCTION(BlueprintCallable, Category = "Team Panel")
	void ShowDefenderTeam();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Team Panel|Events")
	void BP_OnTeamSwapped(ETeamSide NewSide);

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UBorder> PanelBackground;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidgetSwitcher> TeamSwitcher;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCheckBox> EnemyToggle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> EnemyNameText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UCheckBox> AllyToggle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> AllyNameText;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UTeamTable> TeamTableClass;

private:
	UFUNCTION()
	void OnEnemyToggled(bool bChecked);

	UFUNCTION()
	void OnAllyToggled(bool bChecked);

	void HandleCurrentUnitChanged();
	void HandleUnitAdded(UUnitViewModel* Unit);
	void HandleDetailsRequested(UUnitViewModel* Unit);
	void ShowTeam(ETeamSide Side);
	UTeamTable* CreateTable(ETeamSide Side);

	UPROPERTY(Transient)
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTacHudViewModelSubsystem> ViewModels = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBattleViewModel> Battle = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTeamTable> AttackerTable = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTeamTable> DefenderTable = nullptr;

	// Side of the last current unit; unset until the first turn
	TOptional<ETeamSide> ActingSide;

	FViewModelBindings Bindings;
	FDelegateHandle UnitAddedHandle;
};
