// Fill out your copyright notice in the Description page of Project Settings.

#include "GameMechanics/Tactical/Grid/Subsystems/TacCombatSubsystem.h"
DEFINE_LOG_CATEGORY(LogKBSCombat);
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacCombatStatisticsService.h"
#include "GameMechanics/Tactical/DamageCalculation.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacAbilityExecutorService.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Combat/CombatDescriptor.h"
#include "GameMechanics/Units/BattleEffects/BattleEffect.h"

namespace
{
	void LogCancellation(const FCombatContext& Context, const TCHAR* Phase)
	{
		UE_LOG(LogKBSCombat, Log, TEXT("[%s CANCELLED] %s's action was cancelled"), Phase,
		       *Context.Attacker->GetName());
	}

	void LogCancellation(const FCombatContext& Context, const FHitInstance& Hit, const TCHAR* Phase)
	{
		UE_LOG(LogKBSCombat, Log, TEXT("[%s CANCELLED] %s -> %s"), Phase, *Context.Attacker->GetName(),
		       *Hit.Target->GetName());
	}

	void LogResolutionEnd(const FCombatContext& Context, const TArray<FCombatHitResult>& Results)
	{
		int32 HitCount = 0, TotalDamage = 0;
		for (const FCombatHitResult& R : Results)
		{
			if (R.bHit)
			{
				++HitCount;
				TotalDamage += R.DamageResult.Damage;
			}
		}
		UE_LOG(LogKBSCombat, Log, TEXT("[RESOLUTION END] %s: %d/%d hit, total_dmg=%d"),
		       *Context.Attacker->GetLogName(), HitCount, Results.Num(), TotalDamage);
	}
}

TArray<FCombatHitResult> UTacCombatSubsystem::ResolveAttack(AUnit* Attacker, TArray<AUnit*> Targets, UCombatDescriptor* Descriptor)
{
	TArray<FCombatHitResult> Results;
	if (!Attacker || !Descriptor || Targets.Num() == 0)
	{
		return Results;
	}

	FCombatContext Context(Attacker, Descriptor, Targets, false);
	if (!Context.Attacker || !Context.AttackerDescriptor || Context.Hits.Num() == 0)
	{
		return Results;
	}
	return ResolveAttackInternal(Context);
}

TArray<FCombatHitResult> UTacCombatSubsystem::ResolveReactionAttack(AUnit* Attacker, TArray<AUnit*> Targets,
                                                                    UCombatDescriptor* Descriptor)
{
	TArray<FCombatHitResult> Results;
	if (!Attacker || !Descriptor || Targets.Num() == 0)
	{
		return Results;
	}

	FCombatContext Context(Attacker, Descriptor, Targets, true);
	if (!Context.Attacker || !Context.AttackerDescriptor || Context.Hits.Num() == 0)
	{
		return Results;
	}
	TGuardValue<bool> ReactionGuard(bResolvingReaction, true);
	return ResolveAttackInternal(Context);
}

FCombatHitResult UTacCombatSubsystem::ResolveEffectTick(AUnit* Target, UCombatDescriptor* Descriptor, float HitChance)
{
	checkf(Target && Descriptor, TEXT("ResolveEffectTick: null Target or Descriptor"));

	float Roll = -1.0f;
	if (Descriptor->IsRequiringAccuracyRoll())
	{
		if (!FDamageCalculation::PerformAccuracyRoll(HitChance, Roll))
		{
			FCombatHitResult Miss = FCombatHitResult::Miss(Target);
			Miss.HitChance    = HitChance;
			Miss.AccuracyRoll = Roll;
			return Miss;
		}
	}

	FDamageResult Damage = FDamageCalculation::CalculateDamageNoAttacker(Descriptor, Target);
	Target->HandleHit(Damage, nullptr);

	FCombatHitResult Result;
	Result.TargetUnit   = Target;
	Result.bHit         = true;
	Result.HitOutcome   = EHitOutcome::Hit;
	Result.DamageResult = Damage;
	Result.HitChance    = Descriptor->IsRequiringAccuracyRoll() ? HitChance : -1.0f;
	Result.AccuracyRoll = Roll;
	return Result;
}

TArray<FCombatHitResult> UTacCombatSubsystem::ResolveAttackInternal(FCombatContext& Context)
{
	TArray<FCombatHitResult> Results;
	LogResolutionStart(Context);
	if (!ExecutePreResolutionPhase(Context))
	{
		for (const FHitInstance& Hit : Context.Hits)
		{
			if (!Hit.Target->IsDead())
				Results.Add(FCombatHitResult::Cancelled(Hit.Target));
		}
		return Results;
	}

	for (FHitInstance& Hit : Context.Hits)
	{
		FCombatHitResult Result;
		ExecuteCalculationPhase(Context, Hit, Result);
		if (!Result.bHit)
		{
			Results.Add(Result);
			continue;
		}
		if (Result.TargetUnit->IsDead())
		{
			UE_LOG(LogKBSCombat, Error, TEXT("[COMBAT] Target %s is dead in calculation phase!"),
			       *Result.TargetUnit->GetName());
			Results.Add(Result);
			continue;
		}
		ExecuteResultApplyPhase(Context, Hit, Result);
		if (Result.bHit && !Result.TargetUnit->IsDead())
		{
			ExecuteSideEffectApplicationPhase(Context, Hit, Result);
			ExecuteEffectApplicationPhase(Context, Hit, Result);
		}
		Results.Add(Result);
	}

	LogResolutionEnd(Context, Results);
	return Results;
}


bool UTacCombatSubsystem::ExecutePreResolutionPhase(FCombatContext& Context)
{
	OnPreResolutionPhase.Broadcast(Context);
	Context.CheckCancellation();
	if (Context.bIsAttackCancelled)
	{
		LogCancellation(Context, TEXT("PRE-RESOLUTION"));
		return false;
	}

	Context.Attacker->EnterCombatResolutionPhase(Context, Context.Hits[0], false);
	for (FHitInstance& Hit : Context.Hits)
	{
		Hit.Target->OnUnitAttacked.Broadcast(Hit.Target, Context.Attacker);
		Context.Attacker->OnUnitAttacks.Broadcast(Context.Attacker, Hit.Target);
		Hit.Target->EnterCombatResolutionPhase(Context, Hit, true);
		Hit.CheckCancellation();
	}

	return true;
}

void UTacCombatSubsystem::ExecuteCalculationPhase(FCombatContext& Context, FHitInstance& Hit,
                                                  FCombatHitResult& OutResult)
{
	OnCalculationPhase.Broadcast(Context, Hit);
	Context.Attacker->EnterCombatCalculationPhase(Context, Hit, false);
	Hit.Target->EnterCombatCalculationPhase(Context, Hit, true);
	Hit.CheckCancellation();
	if (Hit.bIsHitCancelled || Context.bIsAttackCancelled)
	{
		LogCancellation(Context, Hit, TEXT("HIT"));
		OutResult = FCombatHitResult::Cancelled(Hit.Target);
		return;
	}

	OutResult.TargetUnit = Hit.Target;
	OutResult.MagnitudePolicy = Context.MagnitudePolicy;
	if (Context.AttackerDescriptor->IsRequiringAccuracyRoll())
	{
		OutResult.HitChance = FDamageCalculation::CalculateHitChance(Context.Attacker, Context.AttackerDescriptor, Hit.Target);
		OutResult.bHit      = FDamageCalculation::PerformAccuracyRoll(OutResult.HitChance, OutResult.AccuracyRoll);
	}
	else
	{
		OutResult.bHit = true;
	}
	OutResult.HitOutcome = OutResult.bHit ? EHitOutcome::Hit : EHitOutcome::Miss;

	if (OutResult.bHit && Context.MagnitudePolicy == EMagnitudePolicy::Damage)
	{
		OutResult.DamageResult = FDamageCalculation::CalculateDamage(Context.Attacker, Context.AttackerDescriptor,
		                                                             Hit.Target);
	}
	else if (OutResult.bHit && Context.MagnitudePolicy == EMagnitudePolicy::Heal)
	{
		OutResult.DamageResult =
			FDamageCalculation::CalculateHeal(Context.Attacker, Context.AttackerDescriptor, Hit.Target);
	}
}

void UTacCombatSubsystem::ExecuteSideEffectApplicationPhase(FCombatContext& Context, FHitInstance& Hit,
                                                            FCombatHitResult& Result)
{
	const FDescriptorSideEffects& SideEffects = Context.AttackerDescriptor->GetSideEffects();
	if (!SideEffects.IsActive())
		return;

	OnSideEffectApplicationPhase.Broadcast(Context, Hit);
	Hit.CheckCancellation();
	if (Hit.bIsHitCancelled || Context.bIsAttackCancelled)
		return;

	if (SideEffects.WardPolicy == EWardApplicationPolicy::Take)
	{
		for (EDamageSource Source : SideEffects.WardSources)
			Hit.Target->GetStats().Defense.Wards.Remove(Source);
	}
	else if (SideEffects.WardPolicy == EWardApplicationPolicy::Give)
	{
		for (EDamageSource Source : SideEffects.WardSources)
			Hit.Target->GetStats().Defense.Wards.Add(Source);
	}

	if (SideEffects.bRemovesDefensiveStance)
	{
		Result.bDefensiveStanceRemoved = Hit.Target->GetStats().Status.IsDefending();
		Hit.Target->GetStats().Status.ClearStatus(EUnitStatus::Defending);
	}
}

void UTacCombatSubsystem::ExecuteEffectApplicationPhase(FCombatContext& Context, FHitInstance& Hit,
                                                        FCombatHitResult& Result)
{
	OnEffectApplicationPhase.Broadcast(Context, Hit);
	Context.Attacker->EnterCombatEffectApplicationPhase(Context, Hit, false);
	Hit.Target->EnterCombatEffectApplicationPhase(Context, Hit, true);
	Hit.CheckCancellation();
	if (Hit.bIsHitCancelled || Context.bIsAttackCancelled)
	{
		LogCancellation(Context, Hit, TEXT("EFFECTS"));
		return;
	}

	for (UBattleEffect* Effect : Context.AttackerDescriptor->GetEffects())
	{
		float EffectChance = -1.0f;
		float EffectRoll   = -1.0f;
		if (Effect->IsRequringRoll())
		{
			EffectChance = FDamageCalculation::CalculateEffectApplication(Context.Attacker, Effect, Hit.Target);
			if (!FDamageCalculation::PerformAccuracyRoll(EffectChance, EffectRoll))
			{
				Result.AppliedEffects.Add({Effect->GetConfig()->GetPrimaryAssetId(), FGuid(), 0,
					EEffectApplicationOutcome::RollMissed, EffectChance, EffectRoll});
				continue;
			}
		}
		TObjectPtr<UBattleEffect> EffectCopy = DuplicateObject(Effect, Hit.Target);
		EffectCopy->PrepareForApply(Context.Attacker, Hit.Target);
		const EEffectApplicationOutcome Outcome = Hit.Target->ApplyEffect(EffectCopy);
		Result.AppliedEffects.Add({EffectCopy->GetConfig()->GetPrimaryAssetId(), EffectCopy->GetEffectId(),
			EffectCopy->GetDuration(), Outcome, EffectChance, EffectRoll});
	}
}

void UTacCombatSubsystem::ExecuteResultApplyPhase(FCombatContext& Context, FHitInstance& Hit, FCombatHitResult& ToApply)
{
	OnResultApplicationPhase.Broadcast(Context, Hit, ToApply.DamageResult);
	Context.Attacker->EnterCombatResultApplyPhase(Context, Hit, ToApply.DamageResult, false);
	Hit.Target->EnterCombatResultApplyPhase(Context, Hit, ToApply.DamageResult, true);
	Hit.CheckCancellation();
	if (Hit.bIsHitCancelled || Context.bIsAttackCancelled)
	{
		LogCancellation(Context, Hit, TEXT("DAMAGE"));
		ToApply.bHit = false;
		ToApply.DamageResult.DamageBlocked += ToApply.DamageResult.Damage;
		ToApply.DamageResult.Damage = 0;
	}
	else
	{
		if (Context.MagnitudePolicy == EMagnitudePolicy::Damage)
			Hit.Target->HandleHit(ToApply.DamageResult, Context.Attacker);
		else if (Context.MagnitudePolicy == EMagnitudePolicy::Heal)
			Hit.Target->ChangeUnitHP(ToApply.DamageResult.Damage);
	}
}

void UTacCombatSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	AbilityExecutorService = NewObject<UTacAbilityExecutorService>(this);
	CombatStatisticsService = NewObject<UTacCombatStatisticsService>(this);
	CombatLogger = MakeUnique<FTacCategoryLogger>(FName("LogKBSCombat"), TEXT("Combat"));
}


void UTacCombatSubsystem::LogResolutionStart(FCombatContext& Context)
{
	TArray<FString> TargetNames;
	for (const FHitInstance& Hit : Context.Hits) { TargetNames.Add(Hit.Target->GetName()); }
	UE_LOG(LogKBSCombat, Log, TEXT("[RESOLUTION START] %s -> [%s] descriptor=%s reaction=%d"),
	       *Context.Attacker->GetLogName(), *FString::Join(TargetNames, TEXT(", ")),
	       Context.AttackerDescriptor ? TEXT("present") : TEXT("none"), Context.bIsReactionHit ? 1 : 0);
}
