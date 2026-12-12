#include "UI/Common/Widgets/ArmourShieldWidget.h"
#include "Components/Image.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameplayTypes/AbilityTypesLibrary.h"

namespace
{
	const FName FillParam(TEXT("Fill"));
	const FName ColorParam(TEXT("Color"));
	const FName FramedParam(TEXT("Framed"));
}

void UArmourShieldWidget::Configure(const FArmourStyle& Style, const FDamageSourceColors& Colors, const FArmourConfig& Config)
{
	checkf(Style.ShieldMaterial, TEXT("UArmourShieldWidget: Style.ShieldMaterial is required"));
	checkf(Config.QuarterThresholds.Num() == 3, TEXT("UArmourShieldWidget: Config.QuarterThresholds needs 3 entries"));
	SourceColors = Colors.Colors;
	QuarterThresholds = Config.QuarterThresholds;
	ShieldMaterial = UMaterialInstanceDynamic::Create(Style.ShieldMaterial, this);
	ShieldImage->SetBrushFromMaterial(ShieldMaterial);
}

int32 UArmourShieldWidget::ArmourToQuarters(const int32 ArmourPercent) const
{
	if (ArmourPercent <= 0)
	{
		return 0;
	}
	int32 Quarters = 1;
	for (const int32 Threshold : QuarterThresholds)
	{
		Quarters += ArmourPercent >= Threshold ? 1 : 0;
	}
	return Quarters;
}

void UArmourShieldWidget::ApplySetup(const FArmourShieldSetup& Setup)
{
	checkf(ShieldMaterial, TEXT("UArmourShieldWidget: ApplySetup before SetStyle"));
	const FLinearColor* Color = SourceColors.Find(Setup.Source);
	checkf(Color, TEXT("UArmourShieldWidget: no colour for damage source %d"), static_cast<int32>(Setup.Source));

	const int32 Quarters = Setup.bImmune ? 4 : ArmourToQuarters(Setup.ArmourPercent);
	const bool bFramed = Setup.bWard || Setup.bImmune;
	const bool bEmpty = Quarters == 0 && !bFramed;

	SetVisibility(bEmpty ? ESlateVisibility::Hidden : ESlateVisibility::Visible);
	if (bEmpty)
	{
		SetToolTipText(FText::GetEmpty());
		return;
	}

	ShieldMaterial->SetScalarParameterValue(FillParam, Quarters / 4.0f);
	ShieldMaterial->SetVectorParameterValue(ColorParam, *Color);
	ShieldMaterial->SetScalarParameterValue(FramedParam, bFramed ? 1.0f : 0.0f);

	const FText SourceName = UAbilityTypesLibrary::GetDamageSourceText(Setup.Source);
	TArray<FText> Parts;
	Parts.Add(FText::Format(NSLOCTEXT("Armour", "ArmourValue", "armour {0}%"), FText::AsNumber(Setup.ArmourPercent)));
	if (Setup.bWard)
	{
		Parts.Add(NSLOCTEXT("Armour", "Ward", "ward"));
	}
	if (Setup.bImmune)
	{
		Parts.Add(NSLOCTEXT("Armour", "Immunity", "immunity"));
	}
	SetToolTipText(FText::Format(NSLOCTEXT("Armour", "Tooltip", "{0}: {1}"),
		SourceName, FText::Join(FText::FromString(TEXT(", ")), Parts)));
}
