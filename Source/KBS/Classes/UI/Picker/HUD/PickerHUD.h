#pragma once
#include "CoreMinimal.h"
#include "UI/Common/HUD/KbsHUD.h"
#include "GameplayTypes/TeamConstants.h"
#include "GameplayTypes/TeamFormation.h"
#include "PickerHUD.generated.h"

class UUnitDefinition;
class UUnitRosterPanel;
class UTeamGridPanel;
class UTextBlock;
class UButton;

UCLASS(Blueprintable)
class KBS_API UPickerHUD : public UKbsHUD
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable) void SwapActiveTeam();
	UFUNCTION(BlueprintCallable) void ToggleAIControlledTeam();
	UFUNCTION(BlueprintCallable) void TryStartBattle();

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UUnitRosterPanel> RosterPanel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTeamGridPanel> TeamGridPanel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> ActiveTeamLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> AITeamLabel;
	// Why the last action was refused; empty otherwise
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> StatusLabel;
	// Details of the right-clicked roster unit
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> UnitInfoLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UButton> SwapTeamButton;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UButton> AITeamButton;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UButton> StartBattleButton;

	// Name of the tactical level to open when starting battle
	UPROPERTY(EditDefaultsOnly, Category = "Picker") FName TacticalLevelName = FName("BaseTestGround");

private:
	void OnUnitDropped(UUnitDefinition* Definition, int32 Lane, int32 Rank);
	void OnSlotCleared(int32 Lane, int32 Rank);
	void ShowUnitInfo(UUnitDefinition* Definition);

	FTeamFormation& GetFormation(ETeamSide Side) { return Side == ETeamSide::Attacker ? AttackerFormation : DefenderFormation; }
	void RefreshTeam();
	void RefreshAITeamLabel();

	UPROPERTY() FTeamFormation AttackerFormation;
	UPROPERTY() FTeamFormation DefenderFormation;

	ETeamSide ActiveTeam = ETeamSide::Attacker;
	ETeamSide AIControlledTeam = ETeamSide::Defender;
};
