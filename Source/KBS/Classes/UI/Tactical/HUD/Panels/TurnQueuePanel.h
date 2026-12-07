#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/HorizontalBox.h"
#include "Components/Widget.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "UI/Tactical/HUD/HudRequests.h"
#include "TurnQueuePanel.generated.h"

class UUnitTurnQueueSlot;
class UPanelWidget;
class UVerticalBox;
class UTextBlock;
class UTurnCounterLabel;
class UTurnQueueViewModel;
class UUnitViewModel;
struct FTacticalHudContext;
class UHudVisualDefinition;

// Panel displaying turn queue: turn counter (also the collapse button), current unit slot, upcoming units
// and a "+N" for those that do not fit. Follows the TurnQueue ViewModel.
// Collapsing hides everything but the turn counter.
UCLASS(Blueprintable)
class KBS_API UTurnQueuePanel : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnUnitDetailsRequested OnUnitDetailsRequested;

	void Init(const FTacticalHudContext& Context);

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
	void OnToggleClicked();

	void SetCollapsed(bool bCollapsed);
	UUnitTurnQueueSlot* CreateSlot(UPanelWidget* Container);

	void HandleQueueChanged();
	void HandleDetailsRequested(UUnitViewModel* Unit);

	UPROPERTY(Transient)
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTurnQueueViewModel> TurnQueue = nullptr;

	bool bCollapsed = false;

	UPROPERTY(Transient)
	TObjectPtr<UUnitTurnQueueSlot> CurrentUnitSlot = nullptr;

	// Pre-allocated, one per shown upcoming unit
	UPROPERTY(Transient)
	TArray<TObjectPtr<UUnitTurnQueueSlot>> QueueSlots;

	FViewModelBindings Bindings;

	// Shown upcoming units; the rest is summarized as "+N"
	static constexpr int32 MAX_QUEUE_SLOTS = 9;
};
