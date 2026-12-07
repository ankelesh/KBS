#include "UI/Common/HUD/EffectBadge.h"
#include "GameMechanics/Units/BattleEffects/BattleEffect.h"
#include "GameMechanics/Units/BattleEffects/BattleEffectDataAsset.h"

FEffectBadgeSetup EffectBadge::FromEffect(const UBattleEffect* Effect)
{
	const UBattleEffectDataAsset* Config = Effect->GetConfig();
	checkf(Config, TEXT("EffectBadge::FromEffect: effect has no config"));

	FEffectBadgeSetup Badge;
	if (!Config->Image.IsNull())
	{
		Badge.Icon = Config->Image.LoadSynchronous();
	}
	Badge.Duration = Effect->GetDuration();
	Badge.Polarity = Effect->GetPolarity();
	static const FTextFormat TooltipFormat(FText::FromString(TEXT("{0}\n{1}")));
	Badge.Tooltip = FText::Format(TooltipFormat, Config->Name, Config->Description);
	return Badge;
}
