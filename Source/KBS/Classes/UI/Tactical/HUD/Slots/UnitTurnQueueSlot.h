#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UnitTurnQueueSlot.generated.h"

class AUnit;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnUnitDetailsRequested, AUnit*, Unit);

// Represents a unit in the turn order queue, displays portrait, name, and rolled initiative
// Managed externally - does not listen to events. Right-click emits OnDetailsRequested.
UCLASS(Blueprintable)
class KBS_API UUnitTurnQueueSlot : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnUnitDetailsRequested OnDetailsRequested;

	// Setup slot with unit, rolled initiative, and current unit flag for visual styling
	UFUNCTION(BlueprintCallable, Category = "Unit Turn Queue")
	void SetupSlot(AUnit* Unit, int32 RolledInitiative, bool bIsCurrentUnit);

	// Clear all widget contents (empties text, clears portrait, resets border)
	UFUNCTION(BlueprintCallable, Category = "Unit Turn Queue")
	void Clear();

	// Reset widget to clean state for pooling/reuse (clears + unbinds)
	UFUNCTION(BlueprintCallable, Category = "Unit Turn Queue")
	void Clean();

protected:
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// UI Components
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UBorder* SlotBorder;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UImage* Portrait;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* UnitName;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* InitiativeLabel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FLinearColor CurrentUnitFrameColor = FLinearColor(0.942708f, 0.610009f, 0.106143f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FLinearColor AttackerFrameColor = FLinearColor(0.376736f, 0.038498f, 0.025096f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FLinearColor DefenderFrameColor = FLinearColor(0.148269f, 0.335069f, 0.020116f);

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AUnit> TrackedUnit = nullptr;

private:
	void UpdateFrameColor(bool bIsCurrentUnit);

public:
	// Blueprint hooks for custom visual styling (empty by default, override to add styling)
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit Turn Queue|Visuals")
	void BP_OnSetupSlot(AUnit* Unit, int32 RolledInitiative, bool bIsCurrentUnit);

	UFUNCTION(BlueprintImplementableEvent, Category = "Unit Turn Queue|Visuals")
	void BP_OnClear();

	UFUNCTION(BlueprintImplementableEvent, Category = "Unit Turn Queue|Visuals")
	void BP_OnClean();
};
