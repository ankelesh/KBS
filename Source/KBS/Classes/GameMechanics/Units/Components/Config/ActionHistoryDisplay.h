#pragma once
#include "CoreMinimal.h"
#include "ActionHistoryDisplay.generated.h"

class UTexture2D;

// How the history widget presents an action or the sequence reward
USTRUCT(BlueprintType)
struct KBS_API FActionHistoryDisplay
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Name;

	// Tooltip body under the name; may be empty
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Description;

	bool operator==(const FActionHistoryDisplay& Other) const
	{
		return Icon == Other.Icon && Name.EqualTo(Other.Name) && Description.EqualTo(Other.Description);
	}
};
