#pragma once

#include "CoreMinimal.h"
#include "Styling/SlateBrush.h"
#include "GameMenuStyle.generated.h"

class UButton;
class USlider;

// Look of the game menu and of the HUD button that opens it
USTRUCT(BlueprintType)
struct KBS_API FGameMenuStyle
{
	GENERATED_BODY()

	// Full-screen layer behind the menu card
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush BackdropBrush;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush ButtonBrush;

	// Hovered and pressed buttons
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush ButtonActiveBrush;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush SliderBarBrush;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush SliderThumbBrush;

	// Hovered thumb
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FSlateBrush SliderThumbActiveBrush;

	void ApplyTo(UButton& Button) const;
	void ApplyTo(USlider& Slider) const;
};
