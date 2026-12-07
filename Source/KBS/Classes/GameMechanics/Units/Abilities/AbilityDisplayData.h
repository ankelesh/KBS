#pragma once
#include "CoreMinimal.h"
#include "AbilityDisplayData.generated.h"
USTRUCT(BlueprintType)
struct KBS_API FAbilityDisplayData
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadWrite, Category = "Ability Display")
	FText AbilityName;
	UPROPERTY(BlueprintReadWrite, Category = "Ability Display")
	TObjectPtr<UTexture2D> Icon = nullptr;
	UPROPERTY(BlueprintReadWrite, Category = "Ability Display")
	int32 RemainingUses = 0;
	UPROPERTY(BlueprintReadWrite, Category = "Ability Display")
	int32 MaxUses = -1;
	UPROPERTY(BlueprintReadWrite, Category = "Ability Display")
	bool bCanExecuteThisTurn = false;
	UPROPERTY(BlueprintReadWrite, Category = "Ability Display")
	FText Description;
	UPROPERTY(BlueprintReadWrite, Category = "Ability Display")
	FText TargetingInfo;
	UPROPERTY(BlueprintReadWrite, Category = "Ability Display")
	bool bIsEmpty = true;
};
