#include "UI/Tactical/HUD/Snapshots/BattleEffectSlotSnapshot.h"
#include "GameMechanics/Units/BattleEffects/BattleEffect.h"
#include "GameMechanics/Units/BattleEffects/BattleEffectDataAsset.h"
#include "GameplayTypes/EffectTypes.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

FEffectBadgeSetup UBattleEffectSlotSnapshot::MakeBadge(UBattleEffect* Effect)
{
	const UBattleEffectDataAsset* Config = Effect->GetConfig();
	checkf(Config, TEXT("UBattleEffectSlotSnapshot::MakeBadge - effect has no config"));

	FEffectBadgeSetup Badge;
	if (!Config->Image.IsNull())
	{
		Badge.Icon = Config->Image.LoadSynchronous();
	}
	Badge.Duration = Effect->GetDuration();
	Badge.Polarity = Effect->GetPolarity();
	Badge.Tooltip = FText::Format(FText::FromString(TEXT("{0}\n{1}")), Config->Name, Config->Description);
	return Badge;
}

void UBattleEffectSlotSnapshot::SetupFromEffect(UBattleEffect* Effect)
{
	if (!Effect || !Effect->GetConfig())
	{
		Clear();
		return;
	}
	SetupFromBadge(MakeBadge(Effect));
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
