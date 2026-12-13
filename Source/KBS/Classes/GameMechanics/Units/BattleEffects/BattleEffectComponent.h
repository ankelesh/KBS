#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTypes/TacMovementTypes.h"
#include "GameplayTags.h"
#include "GameplayTypes/EffectTypes.h"
#include "GameplayTypes/LogTypesLibrary.h"
#include "BattleEffectComponent.generated.h"
class UBattleEffect;
class AUnit;

// Fired after ActiveEffects gained or lost an entry, or durations were prolonged; the list is already updated when listeners run
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnActiveEffectsChanged);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class KBS_API UBattleEffectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnActiveEffectsChanged OnActiveEffectsChanged;

	UBattleEffectComponent();
	virtual void BeginPlay() override;
	EEffectApplicationOutcome AddEffect(UBattleEffect* Effect);
	void RemoveEffect(UBattleEffect* Effect);
	void RemoveEffect(FName StackingId);
	void RemoveEffect(const FGuid EffectId);
	void ClearAllEffects();
	// Adds Turns to every timed effect and returns the prolonged ones
	TArray<UBattleEffect*> ProlongTimedEffects(int32 Turns);
	const TArray<TObjectPtr<UBattleEffect>>& GetActiveEffects() const { return ActiveEffects; }

	// Quering
	bool HasEffectWithTag(const FGameplayTag& Tag) const;
	int32 CountEffectsWithTag(const FGameplayTag& Tag) const;
	TArray<UBattleEffect*> GetEffectsMatching(
		TOptional<FGameplayTag> Tag,
		TOptional<EEffectPolarity> PolarityFilter = {},
		TOptional<bool> DispellableFilter = {}) const;
	int32 DispelEffects(
		TOptional<EEffectPolarity> PolarityFilter = {},
		TOptional<FGameplayTag> TagFilter = {},
		int32 MaxToRemove = MAX_int32);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Effects")
	TArray<TObjectPtr<UBattleEffect>> ActiveEffects;

private:
	AUnit* GetOwnerUnit() const;
	UFUNCTION()
	void OnOwnerTurnStart(AUnit* Unit);
	UFUNCTION()
	void OnOwnerTurnEnd(AUnit* Unit);
	UFUNCTION()
	void OnOwnerAttacked(AUnit* Victim, AUnit* Attacker);
	UFUNCTION()
	void OnOwnerAttacks(AUnit* Attacker, AUnit* Target);
	UFUNCTION()
	void OnOwnerMoved(AUnit* Unit, const FTacMovementVisualData& MovementData);
	UFUNCTION()
	void OnOwnerDied(AUnit* Unit);
	
	void BroadcastToEffects(TFunctionRef<void(UBattleEffect*)> Notify, bool bCheckExpiry = true);
	UBattleEffect* FindByStackingId(FName StackingId) const;
	int32 CountByStackingId(FName StackingId) const;
	void ApplyEffect(UBattleEffect* Effect);
	void ExecuteReapplyDecision(EReapplyDecision Decision,
		UBattleEffect* OldEffect, UBattleEffect* NewEffect);
};
