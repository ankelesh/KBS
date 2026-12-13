#pragma once
#include "CoreMinimal.h"
#include "GameplayTypes/CombatDescriptorTypes.h"
#include "GameplayTypes/DamageTypes.h"
#include "GameplayTypes/LogTypesLibrary.h"
#include "CombatTypes.generated.h"

class AUnit;
class UBattleEffect;
class UUnitAbility;
class UCombatDescriptor;

USTRUCT()
struct FAppliedEffectRef
{
	GENERATED_BODY()

	UPROPERTY()
	FPrimaryAssetId AssetId;

	UPROPERTY()
	FGuid InstanceId;

	UPROPERTY()
	int32 FinalDuration = 0;

	UPROPERTY()
	EEffectApplicationOutcome Outcome = EEffectApplicationOutcome::Rejected;

	// Effect application roll data. -1 = no roll required (bIsAccuracyDependent false).
	UPROPERTY()
	float AppChance = -1.0f;
	UPROPERTY()
	float AppRoll = -1.0f;

	bool WasApplied() const
	{
		return Outcome == EEffectApplicationOutcome::Applied
			|| Outcome == EEffectApplicationOutcome::Replaced
			|| Outcome == EEffectApplicationOutcome::Stacked
			|| Outcome == EEffectApplicationOutcome::Refreshed;
	}
};

USTRUCT(BlueprintType)
struct FDamageResult
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Damage = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 DamageBlocked = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EDamageSource DamageSource = EDamageSource::Physical;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EDamageSource WardSpent = EDamageSource::None;
};

USTRUCT(BlueprintType)
struct FHitInstance
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	AUnit* Attacker = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	AUnit* Target = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsHitCancelled = false;
	UPROPERTY()
	TArray<UUnitAbility*> InterferingAbilities;

	void Reset();
	FHitInstance() = default;
	explicit FHitInstance(AUnit* TargetUnit, AUnit* AttackerUnit, UCombatDescriptor* Descriptor);
	void Interfere(UUnitAbility* Ability, bool bIsCancelled = false);
	void CheckCancellation();
	~FHitInstance();
};

USTRUCT(BlueprintType)
struct FCombatContext
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	AUnit* Attacker = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FHitInstance> Hits = TArray<FHitInstance>();
	UPROPERTY()
	TObjectPtr<UCombatDescriptor> AttackerDescriptor = nullptr;
	UPROPERTY()
	TArray<UUnitAbility*> InterferingAbilities = TArray<UUnitAbility*>();
	UPROPERTY()
	bool bIsAttackCancelled = false;
	UPROPERTY()
	bool bIsReactionHit = false;
	UPROPERTY()
	EMagnitudePolicy MagnitudePolicy = EMagnitudePolicy::Damage;

	void Reset();
	FCombatContext() = default;
	explicit FCombatContext(AUnit* AttackerUnit, UCombatDescriptor* Descriptor, TArray<AUnit*> Targets,
	                        bool bIsReaction = false);
	void Interfere(UUnitAbility* Ability, bool bIsCancelled = false);
	void CheckCancellation();
	~FCombatContext();
};


UENUM(BlueprintType)
enum class EHitOutcome : uint8
{
	Hit,
	Miss,
	Immune,
	Warded,
	Cancelled
};

USTRUCT(BlueprintType)
struct FCombatHitResult
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FDamageResult DamageResult;
	UPROPERTY()
	TArray<FAppliedEffectRef> AppliedEffects;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AUnit> TargetUnit = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHit = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bProcessingSucceeded = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EHitOutcome HitOutcome = EHitOutcome::Miss;
	// Tells what DamageResult.Damage means: health taken or restored
	UPROPERTY()
	EMagnitudePolicy MagnitudePolicy = EMagnitudePolicy::Damage;
	// Computed accuracy chance (0-100). -1 means no roll was required (guaranteed hit).
	UPROPERTY()
	float HitChance = -1.0f;
	// Actual roll value (0-100). Meaningful only when HitChance >= 0.
	UPROPERTY()
	float AccuracyRoll = -1.0f;
	UPROPERTY()
	bool bDefensiveStanceRemoved = false;

	static FCombatHitResult ProcessingError()
	{
		FCombatHitResult Res;
		Res.bProcessingSucceeded = false;
		return Res;
	}

	static FCombatHitResult Miss(AUnit* Target)
	{
		FCombatHitResult Res;
		Res.TargetUnit = Target;
		Res.HitOutcome = EHitOutcome::Miss;
		return Res;
	}

	static FCombatHitResult Immune(AUnit* Target)
	{
		FCombatHitResult Res;
		Res.TargetUnit = Target;
		Res.HitOutcome = EHitOutcome::Immune;
		return Res;
	}

	static FCombatHitResult Warded(AUnit* Target)
	{
		FCombatHitResult Res;
		Res.TargetUnit = Target;
		Res.HitOutcome = EHitOutcome::Warded;
		return Res;
	}

	static FCombatHitResult Cancelled(AUnit* Target)
	{
		FCombatHitResult Res;
		Res.TargetUnit = Target;
		Res.HitOutcome = EHitOutcome::Cancelled;
		return Res;
	}
};

USTRUCT(BlueprintType)
struct FPreviewHitResult
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float HitProbability = 0.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FDamageResult DamageResult;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EffectApplicationProbability = 0.0f;
};

USTRUCT(BlueprintType)
struct FResolvedTargets
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AUnit> ClickedTarget = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<AUnit> ClickedCorpse = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<TObjectPtr<AUnit>> SecondaryTargets;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bWasCellEmpty = false;

	TArray<AUnit*> GetAllTargets() const
	{
		TArray<AUnit*> AllTargets;
		if (ClickedTarget)
		{
			AllTargets.Add(ClickedTarget);
		}
		AllTargets.Append(SecondaryTargets);
		return AllTargets;
	}

	bool IsCorpseBlocked() const
	{
		return ClickedCorpse && ClickedTarget;
	}

	static FResolvedTargets MakeEmpty()
	{
		return FResolvedTargets();
	}
};

USTRUCT(BlueprintType)
struct FTeamCombatStats
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 TotalDamage = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Hits = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Misses = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 EffectsApplied = 0;

	void Reset()
	{
		TotalDamage = 0;
		Hits = 0;
		Misses = 0;
		EffectsApplied = 0;
	}
};
