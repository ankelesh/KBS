#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "UI/Common/Widgets/EffectBadgeSetup.h"
#include "MedallionTypes.generated.h"

class UMaterialInterface;
class UTexture2D;

UENUM(BlueprintType)
enum class EMedallionActState : uint8
{
	CannotAct UMETA(DisplayName = "Cannot Act"),   // blocked by statuses, or delayed and unable to move
	Acted     UMETA(DisplayName = "Acted"),        // already acted this turn
	CanAct    UMETA(DisplayName = "Can Act"),      // will act or is acting now
	Flanking  UMETA(DisplayName = "Flanking"),     // delay ticking, nothing usable while flanking
};

// Everything the medallion displays. The owning panel fills it; the medallion reads nothing else.
USTRUCT(BlueprintType)
struct KBS_API FMedallionSetup
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Portrait")
	TObjectPtr<UTexture2D> Portrait = nullptr;

	// Circle crop on the portrait texture, normalized UV space
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Portrait")
	FVector2D PortraitCenter = FVector2D(0.5, 0.5);

	// Normalized to texture width
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Portrait")
	float PortraitRadius = 0.5f;

	// Same team as the viewing player
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Team")
	bool bAlly = true;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Act")
	EMedallionActState ActState = EMedallionActState::CanAct;

	// Flank delay turns left; shown whenever above 0, in any state
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Act")
	int32 FlankDelay = 0;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health")
	int32 CurrentHealth = 0;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health")
	int32 MaxHealth = 1;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects")
	bool bHasBuff = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta = (EditCondition = "bHasBuff"))
	FEffectBadgeSetup Buff;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects")
	bool bHasDebuff = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects", meta = (EditCondition = "bHasDebuff"))
	FEffectBadgeSetup Debuff;
};

USTRUCT(BlueprintType)
struct KBS_API FActStateColors
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor CannotActColor = FLinearColor(0.75f, 0.2f, 0.2f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor ActedColor = FLinearColor(0.85f, 0.7f, 0.15f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor CanActColor = FLinearColor(0.25f, 0.65f, 0.25f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FLinearColor FlankingColor = FLinearColor(0.2f, 0.4f, 0.8f, 1.0f);

	FLinearColor ActColor(const EMedallionActState State) const
	{
		switch (State)
		{
		case EMedallionActState::CannotAct: return CannotActColor;
		case EMedallionActState::Acted:     return ActedColor;
		case EMedallionActState::CanAct:    return CanActColor;
		case EMedallionActState::Flanking:  return FlankingColor;
		default: checkNoEntry(); return FLinearColor::Transparent;
		}
	}
};

USTRUCT(BlueprintType)
struct KBS_API FMedallionConfig
{
	GENERATED_BODY()

	// Health ratio below this is red
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health", meta = (ClampMin = "0", ClampMax = "1"))
	float LowHealthThreshold = 0.33f;

	// Health ratio below this (and not low) is yellow, otherwise green
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health", meta = (ClampMin = "0", ClampMax = "1"))
	float MediumHealthThreshold = 0.66f;
};

// Medallion look. Lives in the HUD visual definition.
USTRUCT(BlueprintType)
struct KBS_API FMedallionStyle
{
	GENERATED_BODY()

	// Circle-mask material. Required scalar/vector/texture params: "Portrait", "Center" (RG), "Radius"
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Portrait")
	TObjectPtr<UMaterialInterface> PortraitMaterial = nullptr;

	// Plate art behind the portrait; drawn untinted, team colour lives on the portrait ring
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Frame")
	FSlateBrush FrameBrush;

	// Ring drawn over the portrait edge: a RoundedBox brush with transparent fill; its outline colour is replaced by the team ring colour
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Frame")
	FSlateBrush PortraitRingBrush;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Frame")
	FLinearColor AllyRingColor = FLinearColor(0.25f, 0.65f, 0.25f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Frame")
	FLinearColor EnemyRingColor = FLinearColor(0.75f, 0.2f, 0.2f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Act")
	TObjectPtr<UTexture2D> CannotActGlyph = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Act")
	TObjectPtr<UTexture2D> ActedGlyph = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Act")
	TObjectPtr<UTexture2D> CanActGlyph = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Act")
	TObjectPtr<UTexture2D> FlankingGlyph = nullptr;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Act")
	FLinearColor CannotActColor = FLinearColor(0.75f, 0.2f, 0.2f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Act")
	FLinearColor ActedColor = FLinearColor(0.85f, 0.7f, 0.15f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Act")
	FLinearColor CanActColor = FLinearColor(0.25f, 0.65f, 0.25f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Act")
	FLinearColor FlankingColor = FLinearColor(0.2f, 0.4f, 0.8f, 1.0f);

	FLinearColor ActColor(const EMedallionActState State) const
	{
		switch (State)
		{
		case EMedallionActState::CannotAct: return CannotActColor;
		case EMedallionActState::Acted:     return ActedColor;
		case EMedallionActState::CanAct:    return CanActColor;
		case EMedallionActState::Flanking:  return FlankingColor;
		default: checkNoEntry(); return FLinearColor::Transparent;
		}
	}

	// Health ratio below this is red
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health", meta = (ClampMin = "0", ClampMax = "1"))
	float LowHealthThreshold = 0.33f;

	// Health ratio below this (and not low) is yellow, otherwise green
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health", meta = (ClampMin = "0", ClampMax = "1"))
	float MediumHealthThreshold = 0.66f;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health")
	FLinearColor LowHealthColor = FLinearColor(0.75f, 0.2f, 0.2f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health")
	FLinearColor MediumHealthColor = FLinearColor(0.85f, 0.7f, 0.15f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Health")
	FLinearColor HighHealthColor = FLinearColor(0.25f, 0.65f, 0.25f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects")
	FLinearColor BuffBackgroundColor = FLinearColor(0.2f, 0.45f, 0.2f, 1.0f);

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Effects")
	FLinearColor DebuffBackgroundColor = FLinearColor(0.6f, 0.15f, 0.15f, 1.0f);
};
