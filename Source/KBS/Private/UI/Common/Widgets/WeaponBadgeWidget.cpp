#include "UI/Common/Widgets/WeaponBadgeWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FName CountParam(TEXT("Count"));

	const FName& GradientColorParam(const int32 Index)
	{
		static const TArray<FName> Names = []
		{
			TArray<FName> Result;
			for (int32 Slot = 0; Slot < FWeaponBadgeStyle::MaxGradientColors; ++Slot)
			{
				Result.Add(FName(*FString::Printf(TEXT("Color%d"), Slot)));
			}
			return Result;
		}();
		return Names[Index];
	}
}

void UWeaponBadgeWidget::SetStyle(const FWeaponBadgeStyle& NewStyle, const TMap<EDamageSource, FLinearColor>& DamageSourceColors)
{
	checkf(NewStyle.GradientMaterial, TEXT("UWeaponBadgeWidget: GradientMaterial is required"));
	TargetLabels = NewStyle.TargetLabels;
	SourceColors = DamageSourceColors;
	GradientMaterial = UMaterialInstanceDynamic::Create(NewStyle.GradientMaterial, this);
	BackgroundImage->SetBrushFromMaterial(GradientMaterial);
}

void UWeaponBadgeWidget::ApplySetup(const FWeaponBadgeSetup& Setup)
{
	checkf(GradientMaterial, TEXT("UWeaponBadgeWidget: ApplySetup before SetStyle"));
	checkf(Setup.Sources.Num() > 0 && Setup.Sources.Num() <= FWeaponBadgeStyle::MaxGradientColors,
		TEXT("UWeaponBadgeWidget: %d damage sources"), Setup.Sources.Num());
	const FText* Label = TargetLabels.Find(Setup.Reach);
	checkf(Label, TEXT("UWeaponBadgeWidget: no label for target reach %d"), static_cast<int32>(Setup.Reach));

	GradientMaterial->SetScalarParameterValue(CountParam, static_cast<float>(Setup.Sources.Num()));
	for (int32 Index = 0; Index < Setup.Sources.Num(); ++Index)
	{
		const FLinearColor* Color = SourceColors.Find(Setup.Sources[Index]);
		checkf(Color, TEXT("UWeaponBadgeWidget: no colour for damage source %d"), static_cast<int32>(Setup.Sources[Index]));
		GradientMaterial->SetVectorParameterValue(GradientColorParam(Index), *Color);
	}

	LabelText->SetText(FText::Format(NSLOCTEXT("Weapon", "Badge", "[{0}] {1}"), FText::AsNumber(Setup.Damage), *Label));
}
