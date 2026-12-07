#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/Widgets/ActionHistoryTypes.h"
#include "ActionHistoryPanel.generated.h"

class AUnit;
class UActionHistorySlot;
class UPanelWidget;
class UTacTurnSubsystem;
class UTacGridSubsystem;
class UUnitActionHistoryComponent;

// Explains the unit's action history: sequence progress on top, below it the reward, the next action to
// collect and the last action that must not be repeated. Collapsed for units without a history component.
// Shown on player-team turns only. Informative only: follows the current unit on turn start and refreshes when the history changes.
// Placed freely in the HUD blueprint, like the charge panel.
UCLASS(Blueprintable)
class KBS_API UActionHistoryPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Action History Panel")
	void Clear();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// Holds one slot per sequence step, created on demand
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UPanelWidget> SequenceRow;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UActionHistorySlot> RewardSlot;

	// Next action of the sequence; collapsed once the sequence is complete
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UActionHistorySlot> NextActionSlot;

	// Previous action; collapsed before the unit's first tracked action
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UActionHistorySlot> ForbiddenActionSlot;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UActionHistorySlot> SequenceSlotClass;

private:
	UFUNCTION()
	void OnTurnStarted(AUnit* Unit);

	UFUNCTION()
	void Refresh();

	void SetupForUnit(AUnit* Unit);
	void UnbindFromHistory();

	FActionHistoryStyle Style;

	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UTacGridSubsystem> GridSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UUnitActionHistoryComponent> History = nullptr;

	UPROPERTY()
	TArray<TObjectPtr<UActionHistorySlot>> SequenceSlots;
};
