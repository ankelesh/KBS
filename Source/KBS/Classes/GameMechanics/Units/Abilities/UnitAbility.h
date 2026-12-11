#pragma once
#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "StructUtils/InstancedStruct.h"
#include "GameplayTypes/DamageTypes.h"
#include "GameplayTypes/AbilityTypes.h"
#include "GameplayTypes/TargetingDescriptor.h"
#include "GameplayTypes/GridCoordinates.h"
#include "GameMechanics/Units/Abilities/AbilityDisplayData.h"
#include "GameplayTypes/CombatTypes.h"
#include "UnitAbility.generated.h"

class UUnitAbilityDefinition;
class UCombatDescriptor;
struct FPreviewHitResult;
struct FTacLogStepBase;
struct FDescriptorEffectConfig;

class AUnit;
class UTacGridSubsystem;
class UTacCombatSubsystem;
class UTacGridMovementService;
class UTacGridCombatSystem;
class UTacGridTargetingService;
class UTacTurnSubsystem;
class UTacAbilityExecutorService;
class UTacLogSubsystem;
struct FCombatContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAbilityAvailabilityChange, const UUnitAbility*, Ability, bool, Available);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAbilityUsed, int32, UsesLeft, bool, Available);
DECLARE_MULTICAST_DELEGATE(FOnPassiveTriggered);
UCLASS(Abstract, Blueprintable)
class KBS_API UUnitAbility : public UObject
{
	GENERATED_BODY()
public:
	virtual void InitializeFromDefinition(UUnitAbilityDefinition* InDefinition, AUnit* InOwner);

	// Clean signature - no context bloat
	virtual FAbilityExecutionResult Execute(FTacCoordinates TargetCell) { return FAbilityExecutionResult{true, DecideTurnRelease()}; };
	virtual bool CanExecute(FTacCoordinates TargetCell) const { return false; };
	virtual bool CanExecute() const { return false; };
	virtual bool RefreshAvailability() const;

	virtual FTargetingDescriptor GetTargeting() const;
	// Needs no target choice: fires on the owner's cell as soon as the player selects it.
	virtual bool IsSelfCast() const;
	virtual bool IsPassive() const;
	virtual bool HasExplicitUses() const { return false; }
	virtual bool IsUsableWhileFlanking() const;
	virtual TMap<FTacCoordinates, FPreviewHitResult> DamagePreview(FTacCoordinates TargetCell) const {return {};};
	// Default: RestoreUses(). Override to change or suppress (e.g. abilities that restore on round end).
	virtual void HandleTurnEnd();
	virtual void Subscribe() {};
	virtual void Unsubscribe() {};
	virtual void AttackTriggerCleanup(FCombatContext& Context) {};
	virtual void HitTriggerCleanup(FHitInstance& Hit) {};
	FGameplayTagContainer GetTags() const; // caches BuildTags() on first call
	virtual FGameplayTagContainer BuildTags() const; // override per ability class
	
	UUnitAbilityDefinition* GetConfig() const { return Config; }
	// Culture-independent name for logs: the definition asset's name
	FString GetLogName() const;
	int32 GetRemainingUses() const { return RemainingUses; }
	const FGuid& GetAbilityId() const { return AbilityId; }
	FString GetDebugString() const;
	AUnit* GetOwner() const { return Owner; }
	void SetOwner(AUnit* NewOwner) { Owner = NewOwner; }
	void ChangeSelection(bool bIsSelected);
	virtual void ConsumeUse();
	virtual void RestoreUses();
	void BroadcastUsage() const;

	UFUNCTION(BlueprintCallable, Category = "Abilities|Display")
	virtual FAbilityDisplayData GetAbilityDisplayData() const;

	UPROPERTY(EditAnywhere, BlueprintAssignable, Category = "Abilities|Events")
	FOnAbilityAvailabilityChange OnAbilityAvailabilityChange;
	UPROPERTY(EditAnywhere, BlueprintAssignable, Category = "Abilities|Events")
	FOnAbilityUsed OnAbilityUsed;
	// A passive or reaction fired and changed the outcome
	FOnPassiveTriggered OnTriggered;
protected:
	void NotifyTriggered() const { OnTriggered.Broadcast(); }
	// Service getters - full chain encapsulated, returns nullptr on any failure
	UTacGridSubsystem* GetGridSubsystem() const;
	UTacGridMovementService* GetMovementService() const;
	UTacGridTargetingService* GetTargetingService() const;
	UTacCombatSubsystem* GetCombatSubsystem() const;
	UTacAbilityExecutorService* GetExecutorService() const;
	UTacTurnSubsystem* GetTurnSubsystem() const;
	UTacLogSubsystem* GetLogSubsystem() const;
	FAbilityContext* GetContext() const;
	
	// Behavior
	virtual EAbilityTurnReleasePolicy DecideTurnRelease() const;
	bool CanActByContext() const;
	// Owner can act and the flank gate passes
	bool OwnerCanAct() const;
	// Not flank-delayed, or usable while flanking
	bool PassesFlankGate() const;
	void SetCompletionTag() const;
	// Records a change of one of the owner's charge resources (Delta < 0 = spent) with its current value.
	// No-op for an invalid tag so callers can pass "free" costs through.
	void AppendChargeStep(TArray<TInstancedStruct<FTacLogStepBase>>& OutSteps, const FGameplayTag& ChargeTag, int32 Delta) const;
	// Creates, applies to Target (this ability's owner is the source) and logs each configured effect.
	// Each entry must name both effect class and config.
	void ApplyConfiguredEffects(AUnit* Target, const TArray<FDescriptorEffectConfig>& Effects,
	                            TArray<TInstancedStruct<FTacLogStepBase>>& OutSteps) const;
	// Answers Target with a reaction attack, logged as a Reaction event under the latest event.
	// Weapon path (bUseWeapon): an auto-attack weapon that reaches Target, its cost is paid.
	// Falls back to OwnDescriptor (may be null) when unused or no weapon reaches; that path is presented with OwnAnimTag.
	// Returns false if nothing fired.
	bool TryFireReactionAttack(AUnit* Target, bool bUseWeapon, UCombatDescriptor* OwnDescriptor,
	                           FGameplayTag OwnAnimTag = FGameplayTag());


	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ability")
	TObjectPtr<UUnitAbilityDefinition> Config;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ability")
	int32 RemainingUses = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ability")
	TObjectPtr<AUnit> Owner;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ability")
	bool bIsCurrent = false;

	UPROPERTY(SaveGame)
	FGuid AbilityId = FGuid::NewGuid();

	mutable FGameplayTagContainer CachedTags;
	mutable bool bTagsCached = false;
};
