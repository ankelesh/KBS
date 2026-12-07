#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UnitTurnQueueSlot.generated.h"

class AUnit;
class UImage;
class UTextBlock;
class UHudVisualDefinition;
class UTacTurnSubsystem;
class UTacGridSubsystem;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnUnitDetailsRequested, AUnit*, Unit);

// Unit in the turn order queue: portrait, team frame, rolled initiative, can-act semaphore and wait mark.
// Managed externally - does not listen to events. Right-click emits OnDetailsRequested.
UCLASS(Blueprintable)
class KBS_API UUnitTurnQueueSlot : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnUnitDetailsRequested OnDetailsRequested;

	// Must be called before SetupSlot
	void SetStyle(const UHudVisualDefinition* InHudVisual);

	UFUNCTION(BlueprintCallable, Category = "Unit Turn Queue")
	void SetupSlot(AUnit* Unit, int32 RolledInitiative, bool bIsCurrentUnit);

	UFUNCTION(BlueprintCallable, Category = "Unit Turn Queue")
	void Clear();

protected:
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

	UPROPERTY(BlueprintReadOnly)
	TWeakObjectPtr<AUnit> TrackedUnit = nullptr;

private:
	UPROPERTY()
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UTacGridSubsystem> GridSubsystem = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PortraitMaterial;
};
