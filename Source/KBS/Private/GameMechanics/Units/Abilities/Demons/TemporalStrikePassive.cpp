#include "GameMechanics/Units/Abilities/Demons/TemporalStrikePassive.h"
#include "GameMechanics/Units/Abilities/Demons/TemporalStrikePassiveDefinition.h"
#include "GameMechanics/Units/BattleEffects/BattleEffect.h"
#include "GameMechanics/Units/BattleEffects/BattleEffectComponent.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Stats/UnitInstantChange.h"
#include "GameplayTypes/CombatTypes.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacLogSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogAbilitySteps.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogPayloads.h"

UTemporalStrikePassiveDefinition::UTemporalStrikePassiveDefinition()
{
	AbilityClass = UTemporalStrikePassive::StaticClass();
	bIsPassive = true;
	Targeting = ETargetReach::Self;
}

void UTemporalStrikePassive::Subscribe()
{
	Owner->OnCombatResolutionEffectApplication.AddUObject(this, &UTemporalStrikePassive::OnEffectApplication);
}

void UTemporalStrikePassive::Unsubscribe()
{
	Owner->OnCombatResolutionEffectApplication.RemoveAll(this);
}

void UTemporalStrikePassive::OnEffectApplication(FCombatContext& Context, FHitInstance& Hit)
{
	if (Context.MagnitudePolicy != EMagnitudePolicy::Damage)
		return;

	const UTemporalStrikePassiveDefinition& Definition = *CastChecked<UTemporalStrikePassiveDefinition>(Config);
	const TArray<UBattleEffect*> Prolonged = Hit.Target->EffectManager->ProlongTimedEffects(Definition.ProlongTurns);
	if (Prolonged.IsEmpty())
		return;

	Hit.Interfere(this, true);

	UTacLogSubsystem* LogSubsystem = GetLogSubsystem();
	check(LogSubsystem);
	const FGuid EventId = LogSubsystem->OpenEvent(ETacLogEventType::Ability, ETacLogEventOrigin::Reaction,
	                                              Owner->GetUnitID(), LogSubsystem->FindLatestEvent());
	FAbilityUsePayload Payload;
	Payload.AbilityAssetId    = Config->GetPrimaryAssetId();
	Payload.AbilityInstanceId = AbilityId;
	for (const UBattleEffect* Effect : Prolonged)
	{
		Payload.Steps.Add(TInstancedStruct<FTacLogStepBase>::Make<FTacLogEffectProlongStep>(
			FTacLogEffectProlongStep::Make(Hit.Target->GetUnitID(), Effect->GetConfig()->GetPrimaryAssetId(),
			                               Effect->GetEffectId(), Definition.ProlongTurns, Effect->GetDuration())));
	}

	FUnitInstantChange Heal;
	Heal.HealFlat = Definition.HealPerEffect * Prolonged.Num();
	const int32 HealApplied = Owner->ApplyInstantChange(Heal);
	Payload.Steps.Add(TInstancedStruct<FTacLogStepBase>::Make<FTacLogInstantChangeStep>(
		FTacLogInstantChangeStep::Make(Owner->GetUnitID(), HealApplied, Owner->GetStats().Health.GetCurrent(), {})));

	NotifyTriggered();
	LogSubsystem->CloseEvent(EventId, TInstancedStruct<FTacLogPayload>::Make<FAbilityUsePayload>(MoveTemp(Payload)));
}
