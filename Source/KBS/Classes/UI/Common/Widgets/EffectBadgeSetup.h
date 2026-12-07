#pragma once

#include "CoreMinimal.h"
#include "GameplayTypes/EffectTypes.h"
#include "EffectBadgeSetup.generated.h"

class UTexture2D;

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
