#pragma once

#include "CoreMinimal.h"
#include "GameplayTypes/DamageTypes.h"
#include "WeaponBadgeTypes.generated.h"

class UMaterialInterface;

USTRUCT(BlueprintType)
struct KBS_API FWeaponBadgeSetup
{
	GENERATED_BODY()

	// Background is filled with these source colours (gradient when more than one)
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<EDamageSource> Sources;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 Damage = 0;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	ETargetReach Reach = ETargetReach::None;

	bool operator==(const FWeaponBadgeSetup&) const = default;
};

USTRUCT(BlueprintType)
struct KBS_API FWeaponConfig
{
	GENERATED_BODY()

	// Short target label; must contain every reach used by weapons
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TMap<ETargetReach, FText> TargetLabels;
};

// Shared look of weapon badges. Source colours come from FArmourStyle.
USTRUCT(BlueprintType)
struct KBS_API FWeaponBadgeStyle
{
	GENERATED_BODY()

	static constexpr int32 MaxGradientColors = 8;

	// Gradient material. Required params: "Count" (scalar), "Color0".."Color7" (vectors)
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UMaterialInterface> GradientMaterial = nullptr;

	// Short target label; must contain every reach used by weapons
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TMap<ETargetReach, FText> TargetLabels;
};
