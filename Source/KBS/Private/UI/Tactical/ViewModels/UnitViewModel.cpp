#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Common/HUD/UnitActState.h"
#include "UI/Common/HUD/ArmourSetup.h"
#include "UI/Common/HUD/EffectBadge.h"
#include "GameMechanics/Units/Abilities/AbilityDisplayData.h"
#include "GameMechanics/Units/Abilities/AbilityInventoryComponent.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"
#include "GameMechanics/Units/Combat/CombatDescriptor.h"
#include "GameMechanics/Units/Combat/Weapon.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/BattleEffects/BattleEffect.h"
#include "GameMechanics/Units/BattleEffects/BattleEffectComponent.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"

namespace
{
	const TArray<EUnitStatus>& DisplayedStatuses()
	{
		static const TArray<EUnitStatus> Statuses = {
			EUnitStatus::Defending, EUnitStatus::Fleeing, EUnitStatus::Pinned,
			EUnitStatus::Silenced, EUnitStatus::Disoriented
		};
		return Statuses;
	}
}

void UUnitViewModel::Bind(AUnit* InUnit, const bool bInAlly)
{
	checkf(InUnit, TEXT("UUnitViewModel::Bind: unit is null"));
	checkf(!Unit, TEXT("UUnitViewModel::Bind: already bound to %s"), *Unit->GetName());

	Unit = InUnit;
	UnitId = InUnit->GetUnitID();
	Side = InUnit->GetTeamSide();
	bAlly = bInAlly;

	Unit->OnHealthChanged.AddDynamic(this, &UUnitViewModel::HandleHealthChanged);
	Unit->OnUnitDied.AddDynamic(this, &UUnitViewModel::HandleDied);
	Unit->OnUnitStatusChanged.AddDynamic(this, &UUnitViewModel::HandleStatusChanged);
	Unit->OnUnitStatsModified.AddDynamic(this, &UUnitViewModel::HandleStatsModified);
	Unit->EffectManager->OnActiveEffectsChanged.AddDynamic(this, &UUnitViewModel::HandleEffectsChanged);

	RefreshFromUnit();
}

void UUnitViewModel::RefreshTurnState(const UTacTurnSubsystem* TurnSubsystem)
{
	TurnState = TurnSubsystem->GetTurnState(Unit);
	UE_MVVM_SET_PROPERTY_VALUE(bWaited, TurnSubsystem->HasWaited(Unit));
	// Status changes such as defending or recovering from a stun raise no unit event; turn boundaries catch them
	RefreshFromUnit();
}

void UUnitViewModel::HandleHealthChanged(AUnit*, int32) { RefreshFromUnit(); }
void UUnitViewModel::HandleDied(AUnit*) { RefreshFromUnit(); }
void UUnitViewModel::HandleStatusChanged(AUnit*, EUnitStatus) { RefreshFromUnit(); }
void UUnitViewModel::HandleStatsModified(AUnit*, FUnitCoreStats&) { RefreshFromUnit(); }
void UUnitViewModel::HandleEffectsChanged() { RefreshFromUnit(); }

void UUnitViewModel::RefreshFromUnit()
{
	const FUnitCoreStats& Stats = Unit->GetStats();

	UE_MVVM_SET_PROPERTY_VALUE(Name, Unit->GetDisplayData().UnitName);
	// Enemy portraits are mirrored to look towards the player's side
	UE_MVVM_SET_PROPERTY_VALUE(Portrait, UnitPortrait::FromUnit(Unit, !bAlly));

	FUnitHealthView NewHealth;
	NewHealth.Current = Stats.Health.GetCurrent();
	NewHealth.Maximum = Stats.Health.GetMaximum();
	NewHealth.bDead = Unit->IsDead();
	UE_MVVM_SET_PROPERTY_VALUE(Health, NewHealth);

	FUnitEffectSummary NewEffects;
	TArray<FEffectBadgeSetup> NewEffectBadges;
	for (const UBattleEffect* Effect : Unit->EffectManager->GetActiveEffects())
	{
		NewEffects.bPositive |= Effect->GetPolarity() == EEffectPolarity::Positive;
		NewEffects.bNegative |= Effect->GetPolarity() == EEffectPolarity::Negative;
		NewEffectBadges.Add(EffectBadge::FromEffect(Effect));
	}
	UE_MVVM_SET_PROPERTY_VALUE(Effects, NewEffects);
	UE_MVVM_SET_PROPERTY_VALUE(EffectBadges, NewEffectBadges);

	UE_MVVM_SET_PROPERTY_VALUE(bDefending, Stats.Status.IsDefending());
	UE_MVVM_SET_PROPERTY_VALUE(bHasWards, Stats.Defense.Wards.GetWards().Num() > 0);
	UE_MVVM_SET_PROPERTY_VALUE(FlankTurns, Stats.Status.FlankTurnsLeft());
	UE_MVVM_SET_PROPERTY_VALUE(Armour, ArmourSetup::AllSources(Stats.Defense));

	FStatlineSetup NewStatline;
	NewStatline.Initiative = Stats.Initiative.GetValue();
	NewStatline.AccuracyPercent = Stats.Accuracy.GetValue();
	NewStatline.DamageResistancePercent = Stats.Defense.DamageReduction.GetValue();
	for (const EUnitStatus Status : DisplayedStatuses())
	{
		if (Stats.Status.IsStatusActive(Status))
		{
			NewStatline.Statuses.Add(Status);
		}
	}
	UE_MVVM_SET_PROPERTY_VALUE(Statline, NewStatline);

	RefreshPassives();
	RefreshWeapons();
	RefreshActState();
}

void UUnitViewModel::RefreshPassives()
{
	TArray<FAbilityBadgeSetup> NewPassives;
	for (const UUnitAbility* Ability : Unit->GetAbilityInventory()->GetPassiveAbilities())
	{
		const FAbilityDisplayData DisplayData = Ability->GetAbilityDisplayData();
		FAbilityBadgeSetup& Badge = NewPassives.AddDefaulted_GetRef();
		Badge.Icon = DisplayData.Icon;
		Badge.Tooltip = FText::FromString(FString::Printf(TEXT("%s\n%s"), *DisplayData.AbilityName, *DisplayData.Description));
	}
	UE_MVVM_SET_PROPERTY_VALUE(Passives, NewPassives);
}

void UUnitViewModel::RefreshWeapons()
{
	TArray<FWeaponBadgeSetup> NewWeapons;
	for (const UWeapon* Weapon : Unit->GetWeapons())
	{
		const FCombatDescriptorStats& WeaponStats = Weapon->GetDescriptor()->GetStats();
		FWeaponBadgeSetup& Badge = NewWeapons.AddDefaulted_GetRef();
		Badge.Sources = WeaponStats.DamageSources.GetValue().Array();
		Badge.Damage = WeaponStats.BaseMagnitude.GetValue();
		Badge.Reach = WeaponStats.TargetReach;
	}
	UE_MVVM_SET_PROPERTY_VALUE(Weapons, NewWeapons);
}

void UUnitViewModel::RefreshActState()
{
	UE_MVVM_SET_PROPERTY_VALUE(ActState, UnitActState::Resolve(Unit, TurnState));
}
