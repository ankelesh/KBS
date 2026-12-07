#include "UI/Common/HUD/UnitPortrait.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Components/Config/UnitVisualDefinition.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/Image.h"

namespace
{
	const FName PortraitParam(TEXT("Portrait"));
	const FName CenterParam(TEXT("Center"));
	const FName RadiusParam(TEXT("Radius"));
}

void UnitPortrait::ApplyCrop(UMaterialInstanceDynamic* Material, UTexture2D* Portrait, const FVector2D& Center, float Radius)
{
	Material->SetTextureParameterValue(PortraitParam, Portrait);
	Material->SetVectorParameterValue(CenterParam, FLinearColor(static_cast<float>(Center.X), static_cast<float>(Center.Y), 0.f, 0.f));
	Material->SetScalarParameterValue(RadiusParam, Radius);
}

UMaterialInstanceDynamic* UnitPortrait::Bind(UImage* Image, const UHudVisualDefinition* HudVisual, UObject* Outer)
{
	checkf(HudVisual->SquarePortraitMaterial, TEXT("UnitPortrait: SquarePortraitMaterial is not set in the HUD visual definition"));
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(HudVisual->SquarePortraitMaterial, Outer);
	Image->SetBrushFromMaterial(Material);
	Image->SetRenderTransformPivot(FVector2D(0.5, 0.5));
	return Material;
}

FUnitPortraitData UnitPortrait::FromUnit(const AUnit* Unit, const bool bMirrored)
{
	const UUnitVisualDefinition* Visual = Unit->GetActiveVisualDefinition();
	checkf(Visual, TEXT("UnitPortrait: unit %s has no visual definition"), *Unit->GetName());
	FUnitPortraitData Data;
	Data.Portrait = Visual->Portrait;
	Data.Center = Visual->PortraitCenter;
	Data.Radius = Visual->PortraitRadius;
	Data.bMirrored = bMirrored;
	return Data;
}

void UnitPortrait::Apply(UImage* Image, UMaterialInstanceDynamic* Material, const FUnitPortraitData& Data)
{
	checkf(Data.Portrait, TEXT("UnitPortrait: portrait texture is required"));
	ApplyCrop(Material, Data.Portrait, Data.Center, Data.Radius);
	Image->SetRenderScale(FVector2D(Data.bMirrored ? -1.0 : 1.0, 1.0));
}
