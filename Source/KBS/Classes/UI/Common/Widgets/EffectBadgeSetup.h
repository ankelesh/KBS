#pragma once

#include "CoreMinimal.h"
#include "GameplayTypes/EffectTypes.h"
#include "EffectBadgeSetup.generated.h"

class UTexture2D;

// Frame colours of effect badges by polarity
USTRUCT(BlueprintType)
struct KBS_API FEffectSlotStyle
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor PositiveFrameColor = FLinearColor(0.0f, 0.8f, 0.0f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor NegativeFrameColor = FLinearColor(0.8f, 0.0f, 0.0f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor NeutralFrameColor = FLinearColor(0.5f, 0.5f, 0.5f, 1.0f);
};

// Plain data for one effect badge (UBattleEffectSlotSnapshot). Used by the effect list and the medallion sockets.
USTRUCT(BlueprintType)
struct KBS_API FEffectBadgeSetup
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UTexture2D> Icon = nullptr;

	// Durations above this are effectively permanent and shown as infinite
	static constexpr int32 MaxDisplayedDuration = 100;

	// Remaining turns; <= 0 or above MaxDisplayedDuration is shown as infinite
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 Duration = 0;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	EEffectPolarity Polarity = EEffectPolarity::Neutral;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText Tooltip;

	bool operator==(const FEffectBadgeSetup& Other) const
	{
		return Icon == Other.Icon && Duration == Other.Duration && Polarity == Other.Polarity && Tooltip.EqualTo(Other.Tooltip);
	}
};
