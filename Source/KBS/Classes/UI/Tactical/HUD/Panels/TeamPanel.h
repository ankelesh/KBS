#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "TeamPanel.generated.h"

class UTeamTable;
class UBattleTeam;
class AUnit;
class UTacGridSubsystem;
class UTacTurnSubsystem;
class UHudVisualDefinition;
class UWidgetSwitcher;
class UCheckBox;
class UTextBlock;

// Shows one team at a time. Two mutually exclusive toggle buttons pick the enemy or the ally team;
// their captions come from the HUD visual definition.
UCLASS(Blueprintable)
class KBS_API UTeamPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Team Panel")
	void Clear();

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

	UFUNCTION()
	void OnTurnStarted(AUnit* Unit);

	void ShowTeam(ETeamSide Side);
	UBattleTeam* GetAITeam() const;

	UPROPERTY()
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY()
	TObjectPtr<UTacGridSubsystem> GridSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UBattleTeam> AttackerTeam = nullptr;

	UPROPERTY()
	TObjectPtr<UBattleTeam> DefenderTeam = nullptr;

	UPROPERTY()
	TObjectPtr<UTeamTable> AttackerTable = nullptr;

	UPROPERTY()
	TObjectPtr<UTeamTable> DefenderTable = nullptr;

	ETeamSide DisplayedTeamSide = ETeamSide::Attacker;
};
