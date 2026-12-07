#pragma once

#include "CoreMinimal.h"
#include "UnitIndicatorTypes.generated.h"

class UTexture2D;

// Shared looks of small unit indicators (team slots, turn queue, medallion). Live in the HUD visual definition.

// Lost-health overlay over a portrait
USTRUCT(BlueprintType)
struct KBS_API FHealthOverlayStyle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor AliveColor = FLinearColor(0.75f, 0.2f, 0.2f, 0.5f);

	// Fills the whole portrait of a dead unit
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor DeadColor = FLinearColor(0.25f, 0.02f, 0.02f, 0.85f);
};

// Effect polarity summary: positive only, negative only, or mixed
USTRUCT(BlueprintType)
struct KBS_API FEffectSemaphoreStyle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor PositiveColor = FLinearColor(0.25f, 0.65f, 0.25f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor NegativeColor = FLinearColor(0.75f, 0.2f, 0.2f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor MixedColor = FLinearColor(0.85f, 0.7f, 0.15f, 1.0f);

	// Unset when there are no effects of either polarity (the semaphore is absent)
	TOptional<FLinearColor> ColorFor(const bool bHasPositive, const bool bHasNegative) const
	{
		if (bHasPositive && bHasNegative)
		{
			return MixedColor;
		}
		if (bHasPositive)
		{
			return PositiveColor;
		}
		if (bHasNegative)
		{
			return NegativeColor;
		}
		return {};
	}
};

// Status marks: defending, waiting, wards dot and flank delay number
USTRUCT(BlueprintType)
struct KBS_API FStatusIndicatorStyle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UTexture2D> DefendingIcon = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UTexture2D> WaitingIcon = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor IconColor = FLinearColor::White;

	// Corner dot, shown only while the unit has any ward
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor WardColor = FLinearColor(0.6f, 0.85f, 1.0f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor FlankDelayColor = FLinearColor::White;
};
