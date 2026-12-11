#pragma once

#include "CoreMinimal.h"
#include "HudTextStyle.generated.h"

class UTextBlock;

// Colour and outline of a HUD text; keeps the font face and size of the target block.
USTRUCT(BlueprintType)
struct KBS_API FHudTextStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FLinearColor Color = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FLinearColor OutlineColor = FLinearColor::Black;

	// 0 disables the outline
	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ClampMin = "0"))
	int32 OutlineSize = 2;

	void ApplyTo(UTextBlock& Text) const;
};
