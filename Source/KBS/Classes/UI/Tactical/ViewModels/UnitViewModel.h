#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "GameplayTagContainer.h"
#include "GameplayTypes/TeamConstants.h"
#include "GameplayTypes/UnitTurnState.h"
#include "UI/Common/HUD/UnitPortrait.h"
#include "UI/Common/Widgets/MedallionTypes.h"
#include "UI/Common/Widgets/ArmourTypes.h"
#include "UI/Common/Widgets/EffectBadgeSetup.h"
#include "UI/Common/Widgets/StatlineTypes.h"
#include "UI/Common/Widgets/WeaponBadgeTypes.h"
#include "GameMechanics/Units/Components/Config/ActionHistoryDisplay.h"
#include "UnitViewModel.generated.h"

class AUnit;
struct FTacMovementVisualData;
class UUnitActionHistoryComponent;
class UUnitChargeComponent;
class UTexture2D;
class UAbilityViewModel;
class UPassiveAbilityViewModel;
class UTacTurnSubsystem;
class UUnitAbility;
enum class EDefaultAbilitySlot : uint8;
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

// A tracked action; views take the icon of the action type from the HUD theme and its name from the HUD visual definition
USTRUCT()
struct FActionHistoryEntry
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTag Action;
	// What switching to the action does for this unit; may be empty
	UPROPERTY()
	FText Description;

	bool operator==(const FActionHistoryEntry& Other) const
	{
		return Action == Other.Action && Description.EqualTo(Other.Description);
	}
};

// Action history of a unit; bTracked is false for units without a history component
USTRUCT()
struct FActionHistoryView
{
	GENERATED_BODY()

	UPROPERTY()
	bool bTracked = false;
	UPROPERTY()
	TArray<FActionHistoryEntry> Sequence;
	// Index of the next step to collect
	UPROPERTY()
	int32 Step = 0;
	UPROPERTY()
	bool bComplete = false;
	UPROPERTY()
	FActionHistoryDisplay Reward;
	// Action is invalid before the unit's first tracked action
	UPROPERTY()
	FActionHistoryEntry Previous;

	bool operator==(const FActionHistoryView&) const = default;
};

// Weapon row of the details popup
USTRUCT()
struct FWeaponDetailsView
{
	GENERATED_BODY()

	UPROPERTY()
	FText Name;
	UPROPERTY()
	int32 Damage = 0;
	UPROPERTY()
	FText DamageTypes;
	UPROPERTY()
	FText TargetType;
	UPROPERTY()
	TArray<FEffectBadgeSetup> Effects;
	UPROPERTY()
	FText Tooltip;

	bool operator==(const FWeaponDetailsView& Other) const
	{
		return Name.EqualTo(Other.Name) && Damage == Other.Damage && DamageTypes.EqualTo(Other.DamageTypes)
			&& TargetType.EqualTo(Other.TargetType) && Effects == Other.Effects && Tooltip.EqualTo(Other.Tooltip);
	}
};

// One charge counter of the unit
USTRUCT()
struct FUnitChargeView
{
	GENERATED_BODY()

	UPROPERTY()
	FGameplayTag Tag;
	UPROPERTY()
	FText Name;
	UPROPERTY()
	TSoftObjectPtr<UTexture2D> Icon;
	UPROPERTY()
	int32 Value = 0;

	bool operator==(const FUnitChargeView& Other) const
	{
		return Tag == Other.Tag && Name.EqualTo(Other.Name) && Icon == Other.Icon && Value == Other.Value;
	}
};

// HUD state of one unit; follows its own unit, turn-order state is refreshed by UTacHudViewModelSubsystem
UCLASS()
class KBS_API UUnitViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	void Bind(AUnit* InUnit, bool bInAlly);
	// Turn order position changes for every unit when the turn order advances
	void RefreshTurnState(const UTacTurnSubsystem* TurnSubsystem);
	// Status changes such as defending or recovering from a stun raise no unit event
	void RefreshTurnStarted();
	// Flank delay ticks and restored uses raise no unit event
	void RefreshTurnEnded();

	const FGuid& GetUnitId() const { return UnitId; }
	ETeamSide GetSide() const { return Side; }
	bool IsAlly() const { return bAlly; }

	const FText& GetName() const { return Name; }
	const FText& GetDescription() const { return Description; }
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
	// Inventory order
	const TArray<TObjectPtr<UPassiveAbilityViewModel>>& GetPassives() const { return Passives; }
	// One shield per damage source; views arrange them with ArmourSetup::Arrange
	const TArray<FArmourShieldSetup>& GetArmour() const { return Armour; }
	const TArray<FWeaponBadgeSetup>& GetWeapons() const { return Weapons; }
	// Same order as GetWeapons
	const TArray<FWeaponDetailsView>& GetWeaponDetails() const { return WeaponDetails; }
	const FStatlineSetup& GetStatline() const { return Statline; }
	UAbilityViewModel* GetDefaultAbility(EDefaultAbilitySlot Slot) const;
	// All optional abilities in inventory order; unusable ones stay listed with IsAvailable false
	const TArray<TObjectPtr<UAbilityViewModel>>& GetOptionalAbilities() const { return OptionalAbilities; }
	// Empty while the spellbook is unavailable
	const TArray<TObjectPtr<UAbilityViewModel>>& GetSpellbook() const { return Spellbook; }
	UAbilityViewModel* GetEquippedAbility() const { return EquippedAbility; }
	// Last ability equipped from the spellbook; kept across turns
	UAbilityViewModel* GetLastSpell() const { return LastSpell; }
	const FActionHistoryView& GetActionHistory() const { return ActionHistory; }
	// Sorted by tag name; empty for units without a charge component
	const TArray<FUnitChargeView>& GetCharges() const { return Charges; }

private:
	UFUNCTION()
	void HandleHealthChanged(AUnit* InUnit, int32 NewHealth);
	UFUNCTION()
	void HandleDied(AUnit* InUnit);
	UFUNCTION()
	void HandleStatusChanged(AUnit* InUnit, EUnitStatus Status);
	UFUNCTION()
	void HandleStatsModified(AUnit* InUnit, FUnitCoreStats& Stats);
	// A move can add or clear the flank delay, which gates abilities and raises no event of its own
	UFUNCTION()
	void HandleMoved(AUnit* InUnit, const FTacMovementVisualData& MovementData);
	UFUNCTION()
	void HandleEffectsChanged();
	UFUNCTION()
	void HandleActiveAbilityChanged(UUnitAbility* Ability);
	UFUNCTION()
	void HandleActionHistoryChanged();
	UFUNCTION()
	void HandleChargeChanged(const FGameplayTag& Tag, int32 NewValue);

	// Everything but the fixed identity fields and passives; Bind only, events and turn boundaries refresh what they touch
	void RefreshAll();
	void RefreshHealth();
	void RefreshEffects();
	void RefreshDefense();
	void RefreshStatline();
	// Keeps the ViewModels of passives still in the inventory
	void RefreshPassives();
	void RefreshWeapons();
	void RefreshCharges();
	void RefreshActState();
	void RefreshAbilities();
	// Created on first use; abilities granted later get theirs then
	UAbilityViewModel* GetAbilityViewModel(UUnitAbility* Ability);

	UPROPERTY()
	TObjectPtr<AUnit> Unit;

	FGuid UnitId;
	FText Description;
	ETeamSide Side = ETeamSide::Attacker;
	bool bAlly = false;
	EUnitTurnState TurnState = EUnitTurnState::Queued;

	UPROPERTY(FieldNotify, Getter)
	FText Name;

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
	TArray<TObjectPtr<UPassiveAbilityViewModel>> Passives;

	UPROPERTY(FieldNotify, Getter)
	TArray<FArmourShieldSetup> Armour;

	UPROPERTY(FieldNotify, Getter)
	TArray<FWeaponBadgeSetup> Weapons;

	UPROPERTY(FieldNotify, Getter)
	TArray<FWeaponDetailsView> WeaponDetails;

	UPROPERTY(FieldNotify, Getter)
	FStatlineSetup Statline;

	// Never pruned: active abilities are never removed from an inventory (only passives are, see Passives)
	UPROPERTY()
	TMap<TObjectPtr<UUnitAbility>, TObjectPtr<UAbilityViewModel>> AbilityViewModels;

	// Indexed by EDefaultAbilitySlot
	UPROPERTY()
	TArray<TObjectPtr<UAbilityViewModel>> DefaultAbilities;

	UPROPERTY(FieldNotify, Getter)
	TArray<TObjectPtr<UAbilityViewModel>> OptionalAbilities;

	UPROPERTY(FieldNotify, Getter)
	TArray<TObjectPtr<UAbilityViewModel>> Spellbook;

	UPROPERTY(FieldNotify, Getter)
	TObjectPtr<UAbilityViewModel> EquippedAbility = nullptr;

	UPROPERTY(FieldNotify, Getter)
	TObjectPtr<UAbilityViewModel> LastSpell = nullptr;

	// Null for units without a history component
	UPROPERTY()
	TObjectPtr<UUnitActionHistoryComponent> History = nullptr;

	UPROPERTY(FieldNotify, Getter)
	FActionHistoryView ActionHistory;

	// Null for units without a charge component
	UPROPERTY()
	TObjectPtr<UUnitChargeComponent> ChargeComponent = nullptr;

	UPROPERTY(FieldNotify, Getter)
	TArray<FUnitChargeView> Charges;
};
