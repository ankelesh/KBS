#include "UI/Tactical/HUD/Snapshots/BattleEffectSlotSnapshot.h"
#include "GameplayTypes/EffectTypes.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UBattleEffectSlotSnapshot::SetStyle(const FEffectSlotStyle& NewStyle)
{
	Style = NewStyle;
	bStyled = true;
}

void UBattleEffectSlotSnapshot::SetupFromBadge(const FEffectBadgeSetup& Badge)
{
	checkf(bStyled, TEXT("UBattleEffectSlotSnapshot: SetStyle must precede SetupFromBadge"));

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
		FLinearColor FrameColor = Style.NeutralFrameColor;
		switch (Badge.Polarity)
		{
			case EEffectPolarity::Positive: FrameColor = Style.PositiveFrameColor; break;
			case EEffectPolarity::Negative: FrameColor = Style.NegativeFrameColor; break;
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
