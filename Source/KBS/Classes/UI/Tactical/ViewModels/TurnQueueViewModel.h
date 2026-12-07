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

	bool operator==(const FTurnQueueEntry&) const = default;
};

UCLASS()
class KBS_API UTurnQueueViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	// Unit is null while no turn is active
	const FTurnQueueEntry& GetCurrent() const { return Current; }
	const TArray<FTurnQueueEntry>& GetUpcoming() const { return Upcoming; }

	void SetQueue(const FTurnQueueEntry& InCurrent, const TArray<FTurnQueueEntry>& InUpcoming)
	{
		UE_MVVM_SET_PROPERTY_VALUE(Current, InCurrent);
		UE_MVVM_SET_PROPERTY_VALUE(Upcoming, InUpcoming);
	}

private:
	UPROPERTY(FieldNotify, Getter)
	FTurnQueueEntry Current;

	UPROPERTY(FieldNotify, Getter)
	TArray<FTurnQueueEntry> Upcoming;
};
