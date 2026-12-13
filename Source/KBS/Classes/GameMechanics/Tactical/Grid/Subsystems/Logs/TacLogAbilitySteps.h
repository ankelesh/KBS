#pragma once
#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "GameplayTagContainer.h"
#include "GameplayTypes/CombatTypes.h"
#include "GameplayTypes/GridCoordinates.h"
#include "GameplayTypes/TeamConstants.h"
#include "GameplayTypes/LogTypesLibrary.h"
#include "GameMechanics/Units/Stats/UnitStatDelta.h"
#include "GameMechanics/Units/Stats/UnitStatusContainer.h"
#include "TacLogAbilitySteps.generated.h"

USTRUCT()
struct KBS_API FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTag Reason;
};

USTRUCT()
struct KBS_API FTacLogHitRecord
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid TargetId;

	UPROPERTY()
	FTacCoordinates TargetCoords;

	UPROPERTY()
	EHitOutcome Outcome = EHitOutcome::Miss;

	UPROPERTY()
	EMagnitudePolicy MagnitudePolicy = EMagnitudePolicy::Damage;

	UPROPERTY()
	FDamageResult DamageResult;

	UPROPERTY()
	TArray<FAppliedEffectRef> AppliedEffects;

	UPROPERTY()
	int32 RemainingHp = 0;

	UPROPERTY()
	bool bKilledTarget = false;

	// Mirrors FCombatHitResult::HitChance. -1 = no roll required.
	UPROPERTY()
	float HitChance = -1.0f;
	// Actual roll value (0-100). Meaningful only when HitChance >= 0.
	UPROPERTY()
	float AccuracyRoll = -1.0f;

	bool IsHeal() const { return MagnitudePolicy == EMagnitudePolicy::Heal; }
	bool CausesHitReaction() const { return Outcome == EHitOutcome::Hit && !IsHeal(); }
};

USTRUCT()
struct KBS_API FTacLogWaitStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid UnitId;

	static FTacLogWaitStep Make(FGuid InUnitId)
	{
		FTacLogWaitStep Step;
		Step.UnitId = InUnitId;
		return Step;
	}
};

USTRUCT()
struct KBS_API FTacLogFleeStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid UnitId;

	UPROPERTY()
	FTacCoordinates UnitCoords;

	UPROPERTY()
	ETeamSide TeamSide = ETeamSide::Attacker;

	static FTacLogFleeStep Make(FGuid InUnitId, FTacCoordinates InCoords, ETeamSide InTeamSide)
	{
		FTacLogFleeStep Step;
		Step.UnitId = InUnitId;
		Step.UnitCoords = InCoords;
		Step.TeamSide = InTeamSide;
		return Step;
	}
};

// A unit's charge resource (UUnitChargeComponent) changed as part of an ability use.
USTRUCT()
struct KBS_API FTacLogChargeStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid UnitId;

	UPROPERTY()
	FGameplayTag ChargeTag;

	// Negative = spent, positive = restored.
	UPROPERTY()
	int32 Delta = 0;

	UPROPERTY()
	int32 NewValue = 0;

	static FTacLogChargeStep Make(FGuid InUnitId, const FGameplayTag& InChargeTag, int32 InDelta, int32 InNewValue)
	{
		FTacLogChargeStep Step;
		Step.UnitId = InUnitId;
		Step.ChargeTag = InChargeTag;
		Step.Delta = InDelta;
		Step.NewValue = InNewValue;
		return Step;
	}
};

// A one-shot irreversible change (heal, ward grant) applied to a unit via AUnit::ApplyInstantChange.
USTRUCT()
struct KBS_API FTacLogInstantChangeStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid UnitId;

	// HP actually restored (after clamping to maximum).
	UPROPERTY()
	int32 HealApplied = 0;

	UPROPERTY()
	int32 NewHealth = 0;

	UPROPERTY()
	TSet<EDamageSource> WardsGranted;

	static FTacLogInstantChangeStep Make(FGuid InUnitId, int32 InHealApplied, int32 InNewHealth,
	                                     const TSet<EDamageSource>& InWardsGranted)
	{
		FTacLogInstantChangeStep Step;
		Step.UnitId = InUnitId;
		Step.HealApplied = InHealApplied;
		Step.NewHealth = InNewHealth;
		Step.WardsGranted = InWardsGranted;
		return Step;
	}
};

// A passive ability was added to / removed from a unit's inventory by a battle effect.
USTRUCT()
struct KBS_API FTacLogAbilityGrantStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid UnitId;

	UPROPERTY()
	FPrimaryAssetId AbilityAssetId;

	UPROPERTY()
	FGuid AbilityInstanceId;

	UPROPERTY()
	bool bGranted = true;

	static FTacLogAbilityGrantStep Make(FGuid InUnitId, const FPrimaryAssetId& InAbilityAssetId,
	                                    FGuid InAbilityInstanceId, bool bInGranted)
	{
		FTacLogAbilityGrantStep Step;
		Step.UnitId = InUnitId;
		Step.AbilityAssetId = InAbilityAssetId;
		Step.AbilityInstanceId = InAbilityInstanceId;
		Step.bGranted = bInGranted;
		return Step;
	}
};

USTRUCT()
struct KBS_API FTacLogMoveStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid UnitId;

	UPROPERTY()
	FTacCoordinates FromCoords;

	UPROPERTY()
	FTacCoordinates ToCoords;

	UPROPERTY()
	bool bIsAnimated = false;

	// Presentation plays this move alongside the next step instead of before it (swap partner)
	UPROPERTY()
	bool bConcurrentWithNext = false;

	static FTacLogMoveStep Make(FGuid InUnitId, FTacCoordinates From, FTacCoordinates To, bool bInIsAnimated,
	                            bool bInConcurrentWithNext = false)
	{
		FTacLogMoveStep Step;
		Step.UnitId = InUnitId;
		Step.FromCoords = From;
		Step.ToCoords = To;
		Step.bIsAnimated = bInIsAnimated;
		Step.bConcurrentWithNext = bInConcurrentWithNext;
		return Step;
	}
};

USTRUCT()
struct KBS_API FTacLogStatAltStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid SourceUnitId;

	UPROPERTY()
	FGuid TargetUnitId;

	UPROPERTY()
	FUnitStatDelta AppliedDelta;

	UPROPERTY()
	EStatModifierRemovalPolicy RemovalPolicy = EStatModifierRemovalPolicy::Permanent;

	static FTacLogStatAltStep Make(FGuid InSourceUnitId, FGuid InTargetUnitId, const FUnitStatDelta& InDelta,
	                               EStatModifierRemovalPolicy InPolicy = EStatModifierRemovalPolicy::Permanent)
	{
		FTacLogStatAltStep Step;
		Step.SourceUnitId  = InSourceUnitId;
		Step.TargetUnitId  = InTargetUnitId;
		Step.AppliedDelta  = InDelta;
		Step.RemovalPolicy = InPolicy;
		return Step;
	}
};

USTRUCT()
struct KBS_API FTacLogEffectSpawnStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid TargetUnitId;

	UPROPERTY()
	FAppliedEffectRef EffectRef;

	static FTacLogEffectSpawnStep Make(FGuid InTargetUnitId, const FAppliedEffectRef& InRef)
	{
		FTacLogEffectSpawnStep Step;
		Step.TargetUnitId = InTargetUnitId;
		Step.EffectRef = InRef;
		return Step;
	}

	// Appends one step per applied effect across all hit results (skips non-applied outcomes).
	static void AppendFromHits(TArray<TInstancedStruct<FTacLogStepBase>>& OutSteps, const TArray<FCombatHitResult>& HitResults);
};

// An effect already on a unit got more turns.
USTRUCT()
struct KBS_API FTacLogEffectProlongStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid TargetUnitId;

	UPROPERTY()
	FPrimaryAssetId EffectAssetId;

	UPROPERTY()
	FGuid EffectInstanceId;

	UPROPERTY()
	int32 AddedTurns = 0;

	UPROPERTY()
	int32 NewDuration = 0;

	static FTacLogEffectProlongStep Make(FGuid InTargetUnitId, const FPrimaryAssetId& InEffectAssetId,
	                                     FGuid InEffectInstanceId, int32 InAddedTurns, int32 InNewDuration)
	{
		FTacLogEffectProlongStep Step;
		Step.TargetUnitId = InTargetUnitId;
		Step.EffectAssetId = InEffectAssetId;
		Step.EffectInstanceId = InEffectInstanceId;
		Step.AddedTurns = InAddedTurns;
		Step.NewDuration = InNewDuration;
		return Step;
	}
};

USTRUCT()
struct KBS_API FTacLogStatusChangeStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid UnitId;

	UPROPERTY()
	EUnitStatus Status = EUnitStatus::Defending;

	UPROPERTY()
	bool bActivated = true;

	// Valid only for ref-counted statuses (TurnBlocked, Pinned, Silenced, Disoriented).
	// Invalid guid for bool-flag statuses (Defending, Fleeing, Channeling, Dead).
	UPROPERTY()
	FGuid ModifierId;

	static FTacLogStatusChangeStep Make(FGuid InUnitId, EUnitStatus InStatus, bool bInActivated,
	                                    FGuid InModifierId = FGuid())
	{
		FTacLogStatusChangeStep Step;
		Step.UnitId      = InUnitId;
		Step.Status      = InStatus;
		Step.bActivated  = bInActivated;
		Step.ModifierId  = InModifierId;
		return Step;
	}

	// Appends one Defending-cleared step per hit that removed the target's defensive stance.
	static void AppendDefendingClearedFromHits(TArray<TInstancedStruct<FTacLogStepBase>>& OutSteps, const TArray<FCombatHitResult>& HitResults);
};

USTRUCT()
struct KBS_API FTacLogCombatStep : public FTacLogStepBase
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid AttackerId;

	UPROPERTY()
	FTacCoordinates AttackerCoords;

	UPROPERTY()
	FGuid PrimaryTargetId;

	UPROPERTY()
	TArray<FTacLogHitRecord> HitRecords;

	// Snapshots of weapon state at simulation time - not re-derived at replay time, since the
	// attacker's loadout/position may have changed by then.
	UPROPERTY()
	FGameplayTag WeaponAnimTag;

	UPROPERTY()
	FSoftObjectPath WeaponDeliveryManifest;

	static FTacLogCombatStep Make(FGuid AttackerId, FTacCoordinates AttackerCoords, FGuid PrimaryTargetId, const TArray<FCombatHitResult>& HitResults, FGameplayTag WeaponAnimTag, FSoftObjectPath WeaponDeliveryManifest = {});
};
