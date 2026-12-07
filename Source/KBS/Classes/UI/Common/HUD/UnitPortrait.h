#pragma once

#include "CoreMinimal.h"

class AUnit;
class UImage;
class UTexture2D;
class UHudVisualDefinition;
class UMaterialInstanceDynamic;

// Everything a portrait image needs; the portrait itself never reads gameplay data
struct FUnitPortraitData
{
	UTexture2D* Portrait = nullptr;
	// Crop in normalized UV space
	FVector2D Center = FVector2D(0.5, 0.5);
	float Radius = 0.5f;
	bool bMirrored = false;
};

// Single source of the square portrait shown by team slots and turn queue slots
namespace UnitPortrait
{
	// Portrait data from the unit's active visual definition; the caller decides mirroring
	KBS_API FUnitPortraitData FromUnit(const AUnit* Unit, bool bMirrored);

	// Fills a portrait crop material ("Portrait", "Center" (RG), "Radius"); shared by square portraits and medallions
	KBS_API void ApplyCrop(UMaterialInstanceDynamic* Material, UTexture2D* Portrait, const FVector2D& Center, float Radius);

	// Binds a fresh square-crop material instance to the image
	KBS_API UMaterialInstanceDynamic* Bind(UImage* Image, const UHudVisualDefinition* HudVisual, UObject* Outer);

	KBS_API void Apply(UImage* Image, UMaterialInstanceDynamic* Material, const FUnitPortraitData& Data);
}
