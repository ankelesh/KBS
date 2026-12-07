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
	Badge.Tooltip = FText::Format(FText::FromString(TEXT("{0}\n{1}")), Config->Name, Config->Description);
	return Badge;
}
