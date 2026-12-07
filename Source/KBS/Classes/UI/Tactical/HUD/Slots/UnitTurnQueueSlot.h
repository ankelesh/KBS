#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "UI/Tactical/HUD/HudRequests.h"
#include "UnitTurnQueueSlot.generated.h"

class UImage;
class UTextBlock;
class UHudVisualDefinition;
class UMaterialInstanceDynamic;
class UUnitViewModel;
struct FTurnQueueEntry;

// Unit in the turn order queue: portrait, team frame, rolled initiative, can-act semaphore and wait mark.
// The panel assigns entries; portrait and act state follow the unit ViewModel. Right-click emits OnDetailsRequested.
UCLASS(Blueprintable)
class KBS_API UUnitTurnQueueSlot : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnUnitDetailsRequested OnDetailsRequested;

	// Must be called before SetEntry
	void SetStyle(const UHudVisualDefinition* InHudVisual);

	// An entry without a unit clears the slot
	void SetEntry(const FTurnQueueEntry& Entry, bool bIsCurrentUnit);

	void Clear();

protected:
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// Tinted by team (or current unit)
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Frame;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Portrait;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> InitiativeLabel;

	// Bar tinted by act state
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> ActSemaphore;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> WaitingIcon;

private:
	void HandlePortraitChanged();
	void HandleActStateChanged();

	UPROPERTY(Transient)
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	// Null while the slot is cleared
	UPROPERTY(Transient)
	TObjectPtr<UUnitViewModel> Unit = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PortraitMaterial;

	FViewModelBindings Bindings;
};
