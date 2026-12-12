#include "UI/Tactical/HUD/Widgets/MedallionWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "UI/Tactical/HUD/Snapshots/BattleEffectSlotSnapshot.h"
#include "UI/Common/HUD/UnitPortrait.h"
#include "Materials/MaterialInstanceDynamic.h"

void UMedallionWidget::Configure(const FMedallionStyle& NewStyle, const FActStateColors& NewActColors, const FEffectSlotStyle& BadgeStyle, const FMedallionConfig& NewConfig)
{
	checkf(NewStyle.PortraitMaterial, TEXT("UMedallionWidget: Style.PortraitMaterial is required"));
	Style = NewStyle;
	ActColors = NewActColors;
	Config = NewConfig;
	PortraitMaterial = UMaterialInstanceDynamic::Create(Style.PortraitMaterial, this);
	PortraitImage->SetBrushFromMaterial(PortraitMaterial);
	FrameImage->SetBrush(Style.FrameBrush);
	BuffBadge->SetStyle(BadgeStyle);
	DebuffBadge->SetStyle(BadgeStyle);
}

void UMedallionWidget::SetMirrored(const bool bMirrored)
{
	SetFlowDirectionPreference(bMirrored ? EFlowDirectionPreference::RightToLeft : EFlowDirectionPreference::Inherit);
	const FVector2D Scale(bMirrored ? -1.f : 1.f, 1.f);
	FrameImage->SetRenderScale(Scale);
	PortraitImage->SetRenderScale(Scale);
}

void UMedallionWidget::ApplySetup(const FMedallionSetup& Setup)
{
	checkf(PortraitMaterial, TEXT("UMedallionWidget: ApplySetup before style was applied"));
	checkf(Setup.MaxHealth > 0, TEXT("UMedallionWidget: MaxHealth must be positive"));

	ApplyPortrait(Setup);
	FSlateBrush RingBrush = Style.PortraitRingBrush;
	RingBrush.OutlineSettings.Color = FSlateColor(Setup.bAlly ? Style.AllyRingColor : Style.EnemyRingColor);
	PortraitRing->SetBrush(RingBrush);
	ApplyAct(Setup);
	ApplyHealth(Setup);
	ApplyBadge(BuffSocket, BuffBackground, BuffBadge,
		Setup.bHasBuff, Setup.Buff, Style.BuffBackgroundColor);
	ApplyBadge(DebuffSocket, DebuffBackground, DebuffBadge,
		Setup.bHasDebuff, Setup.Debuff, Style.DebuffBackgroundColor);
}

void UMedallionWidget::ApplyPortrait(const FMedallionSetup& Setup) const
{
	UnitPortrait::ApplyCrop(PortraitMaterial, Setup.Portrait, Setup.PortraitCenter, Setup.PortraitRadius);
}

void UMedallionWidget::ApplyAct(const FMedallionSetup& Setup) const
{
	UTexture2D* Glyph = nullptr;
	switch (Setup.ActState)
	{
	case EMedallionActState::CannotAct:
		Glyph = Style.CannotActGlyph;
		break;
	case EMedallionActState::Acted:
		Glyph = Style.ActedGlyph;
		break;
	case EMedallionActState::CanAct:
		Glyph = Style.CanActGlyph;
		break;
	case EMedallionActState::Flanking:
		Glyph = Style.FlankingGlyph;
		break;
	default:
		checkNoEntry();
	}

	ActBackground->SetColorAndOpacity(ActColors.ActColor(Setup.ActState));
	if (Glyph)
	{
		ActGlyph->SetBrushFromTexture(Glyph);
	}
	ActGlyph->SetVisibility(Glyph ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	const bool bDelayed = Setup.FlankDelay > 0;
	FlankDelayText->SetText(bDelayed ? FText::AsNumber(Setup.FlankDelay) : FText::GetEmpty());
	FlankDelayText->SetVisibility(bDelayed ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	// In the Flanking state ActGlyph already is the flank icon
	const bool bShowFlankGlyph = bDelayed && Setup.ActState != EMedallionActState::Flanking && Style.FlankingGlyph;
	if (bShowFlankGlyph)
	{
		FlankGlyph->SetBrushFromTexture(Style.FlankingGlyph);
	}
	FlankGlyph->SetVisibility(bShowFlankGlyph ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UMedallionWidget::ApplyHealth(const FMedallionSetup& Setup) const
{
	const float Ratio = static_cast<float>(Setup.CurrentHealth) / static_cast<float>(Setup.MaxHealth);
	const FLinearColor& Color = Ratio < Config.LowHealthThreshold ? Style.LowHealthColor
		: Ratio < Config.MediumHealthThreshold ? Style.MediumHealthColor
		: Style.HighHealthColor;

	HealthBackground->SetColorAndOpacity(Color);
	CurrentHealthText->SetText(FText::AsNumber(Setup.CurrentHealth));
	MaxHealthText->SetText(FText::Format(NSLOCTEXT("Medallion", "MaxHealth", "/{0}"), FText::AsNumber(Setup.MaxHealth)));
}

void UMedallionWidget::ApplyBadge(UWidget* Socket, UImage* Background, UBattleEffectSlotSnapshot* BadgeWidget,
	const bool bPresent, const FEffectBadgeSetup& Badge, const FLinearColor& BackgroundColor)
{
	Socket->SetVisibility(bPresent ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (!bPresent)
	{
		return;
	}

	Background->SetColorAndOpacity(BackgroundColor);
	BadgeWidget->SetupFromBadge(Badge);
}
