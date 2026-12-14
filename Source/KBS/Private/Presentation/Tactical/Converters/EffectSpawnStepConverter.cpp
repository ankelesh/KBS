#include "Presentation/Tactical/Converters/EffectSpawnStepConverter.h"
#include "Presentation/Tactical/TacticalPresentationBuilderConfig.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogAbilitySteps.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/BattleEffects/BattleEffectDataAsset.h"
#include "GameMechanics/Units/BattleEffects/StatusBattleEffectDataAsset.h"
#include "Sound/SoundBase.h"
#include "Presentation/Tactical/Actions/FloatingTextPresentationAction.h"
#include "Presentation/Tactical/Converters/CombatSoundActions.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"
#include "Engine/AssetManager.h"

namespace
{
	// A status effect is heard as its status, so its status change step stays silent.
	USoundBase* ResolveApplySound(const UBattleEffectDataAsset& Effect, const FPresentationBuildContext& Context)
	{
		using namespace TacticalLogConverters;

		if (Effect.AppliedSFX)
		{
			return Effect.AppliedSFX;
		}
		if (Effect.IsA<UStatusBattleEffectDataAsset>())
		{
			return FindCombatSound(Context, TAG_AUDIO_COMBAT_STATUS);
		}
		switch (Effect.Polarity)
		{
		case EEffectPolarity::Positive: return FindCombatSound(Context, TAG_AUDIO_COMBAT_BUFF);
		case EEffectPolarity::Negative: return FindCombatSound(Context, TAG_AUDIO_COMBAT_DEBUFF);
		default: return nullptr;
		}
	}
}

void TacticalLogConverters::ConvertEffectSpawnStep(const FTacLogEffectSpawnStep& Step, const FPresentationBuildContext& Context,
                                                   TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions)
{
	AUnit* const* FoundUnit = Context.UnitLookup->Find(Step.TargetUnitId);
	checkf(FoundUnit, TEXT("Effect spawn step references unit %s - unit is present in UnitLookup"), *Step.TargetUnitId.ToString());

	// Asset must already be loaded - it was loaded to apply the effect during real gameplay.
	const UBattleEffectDataAsset* EffectAsset = Cast<UBattleEffectDataAsset>(
		UAssetManager::Get().GetPrimaryAssetObject(Step.EffectRef.AssetId));
	checkf(EffectAsset, TEXT("Effect spawn step references unloaded/invalid effect asset %s"), *Step.EffectRef.AssetId.ToString());

	const FLinearColor Color = [&]
	{
		if (Context.Config)
		{
			switch (EffectAsset->Polarity)
			{
			case EEffectPolarity::Positive: return Context.Config->EffectSpawnPositiveColor;
			case EEffectPolarity::Negative: return Context.Config->EffectSpawnNegativeColor;
			default: return Context.Config->EffectSpawnNeutralColor;
			}
		}
		switch (EffectAsset->Polarity)
		{
		case EEffectPolarity::Positive: return FLinearColor::Green;
		case EEffectPolarity::Negative: return FLinearColor::Red;
		default: return FLinearColor::White;
		}
	}();

	UFloatingTextPresentationAction* Action = NewObject<UFloatingTextPresentationAction>();
	Action->Context.Actor = *FoundUnit;
	Action->Context.Text = EffectAsset->Name;
	Action->Context.Color = Color;
	OutActions.Add(Action);

	if (Step.EffectRef.WasApplied())
	{
		AppendSoundAction(*FoundUnit, ResolveApplySound(*EffectAsset, Context), OutActions);
	}
}
