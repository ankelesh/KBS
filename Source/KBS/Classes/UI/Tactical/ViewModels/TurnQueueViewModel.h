#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "TurnQueueViewModel.generated.h"

class UUnitViewModel;

USTRUCT()
struct FTurnQueueEntry
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UUnitViewModel> Unit = nullptr;

	// Initiative rolled for this place in the order
	UPROPERTY()
	int32 Initiative = 0;

	// Delayed by waiting; views show the wait mark instead of the initiative
	UPROPERTY()
	bool bWaiting = false;

	bool operator==(const FTurnQueueEntry&) const = default;
};

// Whole turn order in one field, so views never see a new current unit with the old upcoming list
USTRUCT()
struct FTurnQueueView
{
	GENERATED_BODY()

	// Unit is null while no turn is active
	UPROPERTY()
	FTurnQueueEntry Current;

	UPROPERTY()
	TArray<FTurnQueueEntry> Upcoming;

	bool operator==(const FTurnQueueView&) const = default;
};

UCLASS()
class KBS_API UTurnQueueViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	const FTurnQueueView& GetQueue() const { return Queue; }
	void SetQueue(const FTurnQueueView& InQueue) { UE_MVVM_SET_PROPERTY_VALUE(Queue, InQueue); }

private:
	UPROPERTY(FieldNotify, Getter, Setter)
	FTurnQueueView Queue;
};
