#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "GameplayTypes/TeamConstants.h"
#include "GameplayTypes/UnitTurnState.h"
#include "UI/Common/HUD/UnitPortrait.h"
#include "UI/Common/Widgets/MedallionTypes.h"
#include "UI/Common/Widgets/AbilityBadgeSetup.h"
#include "UI/Common/Widgets/ArmourTypes.h"
#include "UI/Common/Widgets/EffectBadgeSetup.h"
#include "UI/Common/Widgets/StatlineTypes.h"
#include "UI/Common/Widgets/WeaponBadgeTypes.h"
#include "UnitViewModel.generated.h"

class AUnit;
class UTacTurnSubsystem;
enum class EUnitStatus : uint8;
struct FUnitCoreStats;

USTRUCT()
struct FUnitHealthView
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Current = 0;
	UPROPERTY()
	int32 Maximum = 0;
	UPROPERTY()
	bool bDead = false;

	bool operator==(const FUnitHealthView&) const = default;
};

// Which effect polarities are active on the unit
USTRUCT()
struct FUnitEffectSummary
{
	GENERATED_BODY()

	UPROPERTY()
	bool bPositive = false;
	UPROPERTY()
	bool bNegative = false;

	bool operator==(const FUnitEffectSummary&) const = default;
};

// HUD state of one unit; follows its own unit, turn-order state is refreshed by UTacHudViewModelSubsystem
UCLASS()
class KBS_API UUnitViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	void Bind(AUnit* InUnit, bool bInAlly);
	void RefreshTurnState(const UTacTurnSubsystem* TurnSubsystem);

	const FGuid& GetUnitId() const { return UnitId; }
	ETeamSide GetSide() const { return Side; }
	bool IsAlly() const { return bAlly; }

	const FString& GetName() const { return Name; }
	const FUnitPortraitData& GetPortrait() const { return Portrait; }
	const FUnitHealthView& GetHealth() const { return Health; }
	EMedallionActState GetActState() const { return ActState; }
	bool HasWaited() const { return bWaited; }
	bool IsDefending() const { return bDefending; }
	const FUnitEffectSummary& GetEffects() const { return Effects; }
	bool HasWards() const { return bHasWards; }
	int32 GetFlankTurns() const { return FlankTurns; }
	// Active effects in application order
	const TArray<FEffectBadgeSetup>& GetEffectBadges() const { return EffectBadges; }
	const TArray<FAbilityBadgeSetup>& GetPassives() const { return Passives; }
	// One shield per damage source; views arrange them with ArmourSetup::Arrange
	const TArray<FArmourShieldSetup>& GetArmour() const { return Armour; }
	const TArray<FWeaponBadgeSetup>& GetWeapons() const { return Weapons; }
	const FStatlineSetup& GetStatline() const { return Statline; }

private:
	UFUNCTION()
	void HandleHealthChanged(AUnit* InUnit, int32 NewHealth);
	UFUNCTION()
	void HandleDied(AUnit* InUnit);
	UFUNCTION()
	void HandleStatusChanged(AUnit* InUnit, EUnitStatus Status);
	UFUNCTION()
	void HandleStatsModified(AUnit* InUnit, FUnitCoreStats& Stats);
	UFUNCTION()
	void HandleEffectsChanged();

	void RefreshFromUnit();
	void RefreshPassives();
	void RefreshWeapons();
	void RefreshActState();

	// For UTacHudViewModelSubsystem::ResolveUnit only
	friend class UTacHudViewModelSubsystem;

	UPROPERTY()
	TObjectPtr<AUnit> Unit;

	FGuid UnitId;
	ETeamSide Side = ETeamSide::Attacker;
	bool bAlly = false;
	EUnitTurnState TurnState = EUnitTurnState::Queued;

	UPROPERTY(FieldNotify, Getter)
	FString Name;

	UPROPERTY(FieldNotify, Getter)
	FUnitPortraitData Portrait;

	UPROPERTY(FieldNotify, Getter)
	FUnitHealthView Health;

	UPROPERTY(FieldNotify, Getter)
	EMedallionActState ActState = EMedallionActState::CanAct;

	UPROPERTY(FieldNotify, Getter = HasWaited)
	bool bWaited = false;

	UPROPERTY(FieldNotify, Getter = IsDefending)
	bool bDefending = false;

	UPROPERTY(FieldNotify, Getter)
	FUnitEffectSummary Effects;

	UPROPERTY(FieldNotify, Getter = HasWards)
	bool bHasWards = false;

	UPROPERTY(FieldNotify, Getter)
	int32 FlankTurns = 0;

	UPROPERTY(FieldNotify, Getter)
	TArray<FEffectBadgeSetup> EffectBadges;

	UPROPERTY(FieldNotify, Getter)
	TArray<FAbilityBadgeSetup> Passives;

	UPROPERTY(FieldNotify, Getter)
	TArray<FArmourShieldSetup> Armour;

	UPROPERTY(FieldNotify, Getter)
	TArray<FWeaponBadgeSetup> Weapons;

	UPROPERTY(FieldNotify, Getter)
	FStatlineSetup Statline;
};
