#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "ActionHistoryTypes.generated.h"

class UTexture2D;

// How an action type (e.g. attack, defend) is shown, the same for every unit
USTRUCT(BlueprintType)
struct KBS_API FActionTypeDisplay
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Name;
};

USTRUCT(BlueprintType)
struct KBS_API FActionHistoryConfig
{
	GENERATED_BODY()

	// Must contain every action tracked by any unit
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TMap<FGameplayTag, FText> ActionNames;
};

// Action types and frame colors of the action history widget. Lives in the HUD visual definition.
USTRUCT(BlueprintType)
struct KBS_API FActionHistoryStyle
{
	GENERATED_BODY()

	// Must contain every action tracked by any unit; icon is required
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TMap<FGameplayTag, FActionTypeDisplay> ActionTypes;

	// Must contain every action tracked by any unit
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TMap<FGameplayTag, TObjectPtr<UTexture2D>> ActionIcons;

	// Sequence step already collected
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor DoneColor = FLinearColor(0.83f, 0.69f, 0.22f, 1.0f);

	// Next sequence step to collect
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor ExpectedColor = FLinearColor(0.75f, 0.77f, 0.8f, 1.0f);

	// Sequence step not collected yet
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor PendingColor = FLinearColor(0.55f, 0.35f, 0.17f, 1.0f);

	// Frame of the action the player must not repeat
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor ForbiddenColor = FLinearColor(0.8f, 0.25f, 0.22f, 1.0f);

	// Frame of the sequence reward
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor RewardColor = FLinearColor(0.83f, 0.69f, 0.22f, 1.0f);
};
