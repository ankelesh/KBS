#include "UI/Tactical/HUD/Snapshots/BattleEffectSlotSnapshot.h"
#include "GameMechanics/Units/BattleEffects/BattleEffect.h"
#include "UI/Common/HUD/EffectBadge.h"
#include "GameplayTypes/EffectTypes.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UBattleEffectSlotSnapshot::SetupFromEffect(UBattleEffect* Effect)
{
	if (!Effect || !Effect->GetConfig())
	{
		Clear();
		return;
	}
	SetupFromBadge(EffectBadge::FromEffect(Effect));
}

void UBattleEffectSlotSnapshot::SetupFromBadge(const FEffectBadgeSetup& Badge)
{
	// Pooled slots are reused without Clear, so an icon-less effect must hide the previous icon
	if (EffectIcon)
	{
		EffectIcon->SetBrushFromTexture(Badge.Icon);
		EffectIcon->SetVisibility(Badge.Icon ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (DurationText)
	{
		const bool bFinite = Badge.Duration > 0 && Badge.Duration <= FEffectBadgeSetup::MaxDisplayedDuration;
		DurationText->SetText(bFinite ? FText::AsNumber(Badge.Duration) : FText::FromString(TEXT("∞")));
		DurationText->SetVisibility(ESlateVisibility::Visible);
	}

	if (EffectFrameBorder)
	{
		FLinearColor FrameColor = NeutralFrameColor;
		switch (Badge.Polarity)
		{
			case EEffectPolarity::Positive: FrameColor = PositiveFrameColor; break;
			case EEffectPolarity::Negative: FrameColor = NegativeFrameColor; break;
			case EEffectPolarity::Neutral: break;
		}
		EffectFrameBorder->SetBrushColor(FrameColor);
	}

	SetToolTipText(Badge.Tooltip);
	SetVisibility(ESlateVisibility::Visible);
}

void UBattleEffectSlotSnapshot::Clear()
{
	if (EffectIcon)
	{
		EffectIcon->SetBrushFromTexture(nullptr);
		EffectIcon->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (DurationText)
	{
		DurationText->SetText(FText::GetEmpty());
		DurationText->SetVisibility(ESlateVisibility::Collapsed);
	}

	SetToolTipText(FText::GetEmpty());
	SetVisibility(ESlateVisibility::Collapsed);
}
