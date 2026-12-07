#pragma once

#include "CoreMinimal.h"
#include "AbilityBadgeSetup.generated.h"

class UTexture2D;

// Plain data for one ability icon (passive slots)
USTRUCT(BlueprintType)
struct KBS_API FAbilityBadgeSetup
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FText Tooltip;

	bool operator==(const FAbilityBadgeSetup& Other) const
	{
		return Icon == Other.Icon && Tooltip.EqualTo(Other.Tooltip);
	}
};
