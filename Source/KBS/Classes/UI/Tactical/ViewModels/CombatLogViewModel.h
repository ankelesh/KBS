#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "CombatLogViewModel.generated.h"

// Display text of the latest sealed tactical log events, oldest first; past MaxLines the oldest line is dropped
UCLASS()
class KBS_API UCombatLogViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxLines = 200;

	const TArray<FString>& GetLines() const { return Lines; }

	void AddLine(const FString& Line)
	{
		if (Lines.Num() == MaxLines)
		{
			Lines.RemoveAt(0, EAllowShrinking::No);
		}
		Lines.Add(Line);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Lines);
	}

private:
	UPROPERTY(FieldNotify, Getter)
	TArray<FString> Lines;
};
