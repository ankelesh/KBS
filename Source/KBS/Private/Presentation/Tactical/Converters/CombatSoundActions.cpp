#include "Presentation/Tactical/Converters/CombatSoundActions.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogAbilitySteps.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Units/Unit.h"
#include "Presentation/Core/Actions/SoundPresentationAction.h"
#include "Presentation/PresentationBuildContext.h"
#include "Presentation/Tactical/TacticalPresentationBuilderConfig.h"
#include "Sound/SoundBase.h"

TacticalLogConverters::EHitSoundKind TacticalLogConverters::ClassifyHitSound(const FTacLogHitRecord& Hit)
{
	if (Hit.Outcome == EHitOutcome::Miss)
	{
		return EHitSoundKind::Miss;
	}
	if (Hit.Outcome != EHitOutcome::Hit)
	{
		return EHitSoundKind::None;
	}
	if (Hit.IsHeal())
	{
		return EHitSoundKind::Heal;
	}
	if (Hit.DamageResult.WardSpent != EDamageSource::None)
	{
		return EHitSoundKind::Ward;
	}
	if (Hit.MagnitudePolicy == EMagnitudePolicy::Damage && Hit.DamageResult.Damage == 0)
	{
		return EHitSoundKind::Immune;
	}
	return EHitSoundKind::Impact;
}

USoundBase* TacticalLogConverters::FindCombatSound(const FPresentationBuildContext& Context, FGameplayTag Tag)
{
	if (!Context.Config || !Context.Config->CombatSounds)
	{
		return nullptr;
	}
	UKbsAudioSubsystem* Audio = Context.GridSubsystem->GetWorld()->GetGameInstance()->GetSubsystem<UKbsAudioSubsystem>();
	return Audio->FindSound({Context.Config->CombatSounds.Get()}, Tag);
}

void TacticalLogConverters::AppendSoundAction(AUnit* Actor, USoundBase* Sound,
                                              TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions)
{
	if (!Sound)
	{
		return;
	}
	USoundPresentationAction* Action = NewObject<USoundPresentationAction>();
	Action->Context.Actor = Actor;
	Action->Context.Sound = Sound;
	OutActions.Add(Action);
}

void TacticalLogConverters::AppendCombatSound(AUnit* Actor, FGameplayTag Tag, const FPresentationBuildContext& Context,
                                              TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions)
{
	AppendSoundAction(Actor, FindCombatSound(Context, Tag), OutActions);
}
