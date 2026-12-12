#pragma once

#include "CoreMinimal.h"
#include "GameplayTypes/DamageTypes.h"
#include "ArmourTypes.generated.h"

class UMaterialInterface;

// One shield of the armour row. Armour is a percentage (90 is the cap).
USTRUCT(BlueprintType)
struct KBS_API FArmourShieldSetup
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	EDamageSource Source = EDamageSource::Physical;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	int32 ArmourPercent = 0;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bWard = false;

	// Immunity fills the shield completely and adds the frame
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	bool bImmune = false;

	bool operator==(const FArmourShieldSetup&) const = default;
};

USTRUCT(BlueprintType)
struct KBS_API FDamageSourceColors
{
	GENERATED_BODY()

	// Must contain every source shown by armour shields and weapon badges
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TMap<EDamageSource, FLinearColor> Colors;
};

USTRUCT(BlueprintType)
struct KBS_API FArmourConfig
{
	GENERATED_BODY()

	// Slots shown by the armour row, in display order
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<EDamageSource> SlotOrder = {
		EDamageSource::Physical, EDamageSource::Fire, EDamageSource::Earth, EDamageSource::Air,
		EDamageSource::Water, EDamageSource::Death, EDamageSource::Mind
	};

	// Ascending armour percents; reaching each one fills one more quarter above the first (any positive armour fills one)
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<int32> QuarterThresholds = { 30, 60, 90 };
};

// Shared look of armour shields. Lives in the HUD visual definition.
USTRUCT(BlueprintType)
struct KBS_API FArmourStyle
{
	GENERATED_BODY()

	// Shield material. Required params: "Fill" (0..1, bottom-up), "Color" (vector), "Framed" (0/1)
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TObjectPtr<UMaterialInterface> ShieldMaterial = nullptr;

	// Slots shown by the armour row, in display order
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<EDamageSource> SlotOrder = {
		EDamageSource::Physical, EDamageSource::Fire, EDamageSource::Earth, EDamageSource::Air,
		EDamageSource::Water, EDamageSource::Death, EDamageSource::Mind
	};

	// Must contain every source in SlotOrder; also used for weapon badges
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TMap<EDamageSource, FLinearColor> SourceColors;

	// Ascending armour percents; reaching each one fills one more quarter above the first (any positive armour fills one)
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	TArray<int32> QuarterThresholds = { 30, 60, 90 };
};
