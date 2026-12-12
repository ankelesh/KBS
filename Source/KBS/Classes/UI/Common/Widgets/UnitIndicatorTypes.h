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

	// Full-colour icons, drawn untinted
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UTexture2D> PositiveIcon = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UTexture2D> NegativeIcon = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UTexture2D> MixedIcon = nullptr;

	// Null when there are no effects of either polarity (the semaphore is absent)
	UTexture2D* IconFor(const bool bHasPositive, const bool bHasNegative) const
	{
		if (bHasPositive && bHasNegative)
		{
			return MixedIcon;
		}
		if (bHasPositive)
		{
			return PositiveIcon;
		}
		if (bHasNegative)
		{
			return NegativeIcon;
		}
		return nullptr;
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
