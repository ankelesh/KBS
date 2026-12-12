#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/Widgets/ActionHistoryTypes.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "UI/Common/Widgets/WidgetSlotPool.h"
#include "ActionHistoryPanel.generated.h"

class UActionHistorySlot;
class UBattleViewModel;
class UBorder;
class UPanelWidget;
class UTextBlock;
class UUnitViewModel;
struct FActionHistoryDisplay;
struct FActionHistoryEntry;
struct FTacticalHudContext;

// Explains the unit's action history: sequence progress on top, below it the reward, the next action to
// collect and the last action that must not be repeated. Collapsed for units without a history component.
// Shown on player-team turns only. Informative only: follows the current unit.
UCLASS(Blueprintable)
class KBS_API UActionHistoryPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	void Init(const FTacticalHudContext& Context);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UBorder> HistoryCard;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> HistoryHeader;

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
	void HandleCurrentUnitChanged();
	void HandleHistoryChanged();
	FActionHistoryDisplay ResolveAction(const FActionHistoryEntry& Entry) const;

	UPROPERTY(Transient)
	FActionHistoryStyle Style;

	UPROPERTY(Transient)
	FActionHistoryConfig Config;

	UPROPERTY(Transient)
	TObjectPtr<UBattleViewModel> Battle = nullptr;

	// The player's current unit; null while an enemy acts
	UPROPERTY(Transient)
	TObjectPtr<UUnitViewModel> ShownUnit = nullptr;

	UPROPERTY(Transient)
	FWidgetSlotPool SequenceSlots;

	FViewModelBindings BattleBindings;
	FViewModelBindings UnitBindings;
};
