#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/HorizontalBox.h"
#include "Components/Widget.h"
#include "TurnQueuePanel.generated.h"

class AUnit;
class UUnitTurnQueueSlot;
class UVerticalBox;
class UTextBlock;
class UTurnCounterLabel;
struct FTacticalHudContext;
class UHudVisualDefinition;
class UTacticalHUD;
class UTacTurnSubsystem;

// Panel displaying turn queue: turn counter (also the collapse button), current unit slot, upcoming units
// and a "+N" for those that do not fit. Updates on TurnSubsystem OnTurnStart event.
// Collapsing hides everything but the turn counter.
UCLASS(Blueprintable)
class KBS_API UTurnQueuePanel : public UUserWidget
{
	GENERATED_BODY()

public:
	void Init(const FTacticalHudContext& Context);

	// Clean widget and clear all slots
	UFUNCTION(BlueprintCallable, Category = "Turn Queue Panel")
	void Clear();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// Always visible; pressing it collapses / expands Content
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTurnCounterLabel> TurnCounter;

	// Everything that collapses: current unit, queue and overflow counter
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UWidget> Content;

	// "+N" of units beyond the shown ones, collapsed when all fit
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> OverflowText;

	// UI Components - Current Unit Section
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UVerticalBox* CurrentUnitContainer;

	// UI Components - Queue Section
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	UHorizontalBox* QueueContainer;

	// Widget class for turn queue slots
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UUnitTurnQueueSlot> UnitTurnQueueSlotClass;

private:
	UFUNCTION()
	void OnTurnStart(AUnit* Unit);

	UFUNCTION()
	void OnUnitDetailsRequested(AUnit* Unit);

	UFUNCTION()
	void OnToggleClicked();

	void SetCollapsed(bool bCollapsed);

	void UpdatePanel();
	void UpdateCurrentUnitSlot(AUnit* CurrentUnit);
	void UpdateQueueSlots(const TArray<AUnit*>& RemainingUnits);

	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UTacticalHUD> OwningHUD = nullptr;

	UPROPERTY()
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	bool bCollapsed = false;

	// Cached current unit slot (1 slot)
	UPROPERTY()
	TObjectPtr<UUnitTurnQueueSlot> CurrentUnitSlot = nullptr;

	// Cached queue slots (pre-allocated)
	UPROPERTY()
	TArray<TObjectPtr<UUnitTurnQueueSlot>> QueueSlots;

	// Shown upcoming units; the rest is summarized as "+N"
	static constexpr int32 MAX_QUEUE_SLOTS = 9;
};
