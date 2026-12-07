#pragma once

#include "CoreMinimal.h"
#include "GameMechanics/Units/Stats/UnitStatusContainer.h"
#include "StatlineTypes.generated.h"

class UTexture2D;

USTRUCT(BlueprintType)
struct KBS_API FStatlineSetup
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 Initiative = 0;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 AccuracyPercent = 0;

	// 0 hides the chip
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 DamageResistancePercent = 0;

	// Only active statuses
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<EUnitStatus> Statuses;

	bool operator==(const FStatlineSetup&) const = default;
};

USTRUCT(BlueprintType)
struct KBS_API FStatlineStyle
{
	GENERATED_BODY()

	// Must contain every status the panel can display (Defending, Fleeing, Pinned, Silenced, Disoriented)
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TMap<EUnitStatus, TObjectPtr<UTexture2D>> StatusIcons;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FVector2D StatusIconSize = FVector2D(20.0, 20.0);
};
