#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "CombatLogViewModel.generated.h"

// Display text of every sealed tactical log event, oldest first. Lines are only appended.
UCLASS()
class KBS_API UCombatLogViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	const TArray<FString>& GetLines() const { return Lines; }

	void AddLine(const FString& Line)
	{
		Lines.Add(Line);
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Lines);
	}

private:
	UPROPERTY(FieldNotify, Getter)
	TArray<FString> Lines;
};
