#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Tactical/ViewModels/PassiveAbilityViewModel.h"
#include "UI/Common/HUD/UnitActState.h"
#include "UI/Common/HUD/ArmourSetup.h"
#include "UI/Common/HUD/EffectBadge.h"
#include "GameMechanics/Units/Abilities/AbilityDisplayData.h"
#include "GameMechanics/Units/Abilities/AbilityInventoryComponent.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"
#include "GameMechanics/Units/Combat/CombatDescriptor.h"
#include "GameMechanics/Units/Combat/Weapon.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "GameMechanics/Units/Components/UnitChargeComponent.h"
#include "GameplayTypes/AbilityTypesLibrary.h"
#include "GameMechanics/Units/BattleEffects/BattleEffect.h"
#include "GameMechanics/Units/BattleEffects/BattleEffectComponent.h"
#include "GameMechanics/Units/Components/UnitActionHistoryComponent.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"

#define LOCTEXT_NAMESPACE "UnitViewModel"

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
	Description = InUnit->GetUnitDefinition()->Description;
	Side = InUnit->GetTeamSide();
	bAlly = bInAlly;
	UE_MVVM_SET_PROPERTY_VALUE(Name, Unit->GetUnitDefinition()->UnitName);
	// Enemy portraits are mirrored to look towards the player's side
	UE_MVVM_SET_PROPERTY_VALUE(Portrait, UnitPortrait::FromUnit(Unit, !bAlly));

	Unit->OnHealthChanged.AddDynamic(this, &UUnitViewModel::HandleHealthChanged);
	Unit->OnUnitDied.AddDynamic(this, &UUnitViewModel::HandleDied);
	Unit->OnUnitStatusChanged.AddDynamic(this, &UUnitViewModel::HandleStatusChanged);
	Unit->OnUnitStatsModified.AddDynamic(this, &UUnitViewModel::HandleStatsModified);
	Unit->OnUnitMoved.AddDynamic(this, &UUnitViewModel::HandleMoved);
	Unit->EffectManager->OnActiveEffectsChanged.AddDynamic(this, &UUnitViewModel::HandleEffectsChanged);

	UAbilityInventoryComponent* Inventory = Unit->GetAbilityInventory();
	for (int32 Slot = 0; Slot < static_cast<int32>(EDefaultAbilitySlot::Count); ++Slot)
	{
		DefaultAbilities.Add(GetAbilityViewModel(Inventory->GetDefaultAbility(static_cast<EDefaultAbilitySlot>(Slot))));
	}
	Inventory->OnActiveAbilityChanged.AddDynamic(this, &UUnitViewModel::HandleActiveAbilityChanged);
	Inventory->OnPassivesChanged.AddUObject(this, &UUnitViewModel::RefreshPassives);
	RefreshPassives();

	History = Unit->FindComponentByClass<UUnitActionHistoryComponent>();
	if (History)
	{
		History->OnHistoryChanged.AddDynamic(this, &UUnitViewModel::HandleActionHistoryChanged);
		HandleActionHistoryChanged();
	}

	ChargeComponent = Unit->FindComponentByClass<UUnitChargeComponent>();
	if (ChargeComponent)
	{
		ChargeComponent->OnChargeChanged.AddDynamic(this, &UUnitViewModel::HandleChargeChanged);
	}

	RefreshAll();
	// After RefreshAll: LastSpell needs the Spellbook filled
	HandleActiveAbilityChanged(Inventory->GetCurrentActiveAbility());
}

void UUnitViewModel::HandleChargeChanged(const FGameplayTag&, int32)
{
	RefreshCharges();
}

void UUnitViewModel::RefreshCharges()
{
	if (!ChargeComponent)
	{
		return;
	}
	TArray<FGameplayTag> Tags = ChargeComponent->GetTrackedTags();
	Tags.Sort([](const FGameplayTag& A, const FGameplayTag& B) { return A.ToString() < B.ToString(); });

	TArray<FUnitChargeView> NewCharges;
	for (const FGameplayTag& Tag : Tags)
	{
		FUnitChargeView& Charge = NewCharges.AddDefaulted_GetRef();
		Charge.Tag = Tag;
		Charge.Name = ChargeComponent->GetChargeName(Tag);
		Charge.Icon = ChargeComponent->GetChargeIcon(Tag);
		Charge.Value = ChargeComponent->GetCharge(Tag);
	}
	UE_MVVM_SET_PROPERTY_VALUE(Charges, NewCharges);
}

void UUnitViewModel::HandleActionHistoryChanged()
{
	FActionHistoryView NewHistory;
	NewHistory.bTracked = true;
	auto MakeEntry = [this](const FGameplayTag& Action)
	{
		FActionHistoryEntry Entry;
		Entry.Action = Action;
		Entry.Description = History->GetActionDescription(Action);
		return Entry;
	};
	for (const FGameplayTag& Action : History->GetSequence())
	{
		NewHistory.Sequence.Add(MakeEntry(Action));
	}
	NewHistory.Step = History->GetSequenceStep();
	NewHistory.bComplete = History->IsSequenceComplete();
	NewHistory.Reward = History->GetSequenceReward();
	if (History->GetPreviousAction().IsValid())
	{
		NewHistory.Previous = MakeEntry(History->GetPreviousAction());
	}
	UE_MVVM_SET_PROPERTY_VALUE(ActionHistory, NewHistory);
}

UAbilityViewModel* UUnitViewModel::GetDefaultAbility(const EDefaultAbilitySlot Slot) const
{
	return DefaultAbilities[static_cast<int32>(Slot)];
}

void UUnitViewModel::RefreshTurnState(const UTacTurnSubsystem* TurnSubsystem)
{
	TurnState = TurnSubsystem->GetTurnState(Unit);
	UE_MVVM_SET_PROPERTY_VALUE(bWaited, TurnSubsystem->HasWaited(Unit));
	RefreshActState();
}

void UUnitViewModel::RefreshTurnStarted()
{
	RefreshStatline();
	RefreshAbilities();
	RefreshActState();
}

void UUnitViewModel::RefreshTurnEnded()
{
	RefreshStatline();
	RefreshAbilities();
}

void UUnitViewModel::HandleHealthChanged(AUnit*, int32)
{
	RefreshHealth();
	RefreshActState();
}

void UUnitViewModel::HandleDied(AUnit*)
{
	RefreshHealth();
	RefreshActState();
}

void UUnitViewModel::HandleStatusChanged(AUnit*, EUnitStatus)
{
	RefreshStatline();
	RefreshAbilities();
	RefreshActState();
}

void UUnitViewModel::HandleStatsModified(AUnit*, FUnitCoreStats&)
{
	RefreshHealth();
	RefreshDefense();
	RefreshStatline();
}

void UUnitViewModel::HandleMoved(AUnit*, const FTacMovementVisualData&)
{
	RefreshStatline();
	RefreshAbilities();
	RefreshActState();
}

// Effects change stats, statuses and weapons without raising their own events
void UUnitViewModel::HandleEffectsChanged()
{
	RefreshEffects();
	RefreshHealth();
	RefreshDefense();
	RefreshStatline();
	RefreshWeapons();
	RefreshAbilities();
	RefreshActState();
}

void UUnitViewModel::HandleActiveAbilityChanged(UUnitAbility* Ability)
{
	UAbilityViewModel* NewEquipped = Ability ? GetAbilityViewModel(Ability) : nullptr;
	if (NewEquipped == EquippedAbility)
	{
		return;
	}
	if (EquippedAbility)
	{
		EquippedAbility->SetEquipped(false);
	}
	if (NewEquipped)
	{
		NewEquipped->SetEquipped(true);
	}
	UE_MVVM_SET_PROPERTY_VALUE(EquippedAbility, NewEquipped);
	if (NewEquipped && Spellbook.Contains(NewEquipped))
	{
		UE_MVVM_SET_PROPERTY_VALUE(LastSpell, NewEquipped);
	}
}

void UUnitViewModel::RefreshAll()
{
	RefreshHealth();
	RefreshEffects();
	RefreshDefense();
	RefreshStatline();
	RefreshWeapons();
	RefreshCharges();
	RefreshAbilities();
	RefreshActState();
}

void UUnitViewModel::RefreshHealth()
{
	const FUnitCoreStats& Stats = Unit->GetStats();
	FUnitHealthView NewHealth;
	NewHealth.Current = Stats.Health.GetCurrent();
	NewHealth.Maximum = Stats.Health.GetMaximum();
	NewHealth.bDead = Unit->IsDead();
	UE_MVVM_SET_PROPERTY_VALUE(Health, NewHealth);
}

void UUnitViewModel::RefreshEffects()
{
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
}

void UUnitViewModel::RefreshDefense()
{
	const FUnitCoreStats& Stats = Unit->GetStats();
	UE_MVVM_SET_PROPERTY_VALUE(bHasWards, Stats.Defense.Wards.GetWards().Num() > 0);
	UE_MVVM_SET_PROPERTY_VALUE(Armour, ArmourSetup::AllSources(Stats.Defense));
}

void UUnitViewModel::RefreshStatline()
{
	const FUnitCoreStats& Stats = Unit->GetStats();
	UE_MVVM_SET_PROPERTY_VALUE(bDefending, Stats.Status.IsDefending());
	UE_MVVM_SET_PROPERTY_VALUE(FlankTurns, Stats.Status.FlankTurnsLeft());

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
}

void UUnitViewModel::RefreshPassives()
{
	TArray<TObjectPtr<UPassiveAbilityViewModel>> NewPassives;
	for (UUnitAbility* Ability : Unit->GetAbilityInventory()->GetPassiveAbilities())
	{
		const TObjectPtr<UPassiveAbilityViewModel>* Existing = Passives.FindByPredicate(
			[Ability](const UPassiveAbilityViewModel* Passive) { return Passive->IsBoundTo(Ability); });
		if (Existing)
		{
			NewPassives.Add(*Existing);
			continue;
		}
		UPassiveAbilityViewModel* Passive = NewObject<UPassiveAbilityViewModel>(this);
		Passive->Bind(Ability);
		NewPassives.Add(Passive);
	}
	UE_MVVM_SET_PROPERTY_VALUE(Passives, NewPassives);
}

void UUnitViewModel::RefreshWeapons()
{
	TArray<FWeaponBadgeSetup> NewWeapons;
	TArray<FWeaponDetailsView> NewDetails;
	for (UWeapon* Weapon : Unit->GetWeapons())
	{
		UCombatDescriptor* Descriptor = Weapon->GetDescriptor();
		const FCombatDescriptorStats& WeaponStats = Descriptor->GetStats();
		FWeaponBadgeSetup& Badge = NewWeapons.AddDefaulted_GetRef();
		Badge.Sources = WeaponStats.DamageSources.GetValue().Array();
		Badge.Damage = WeaponStats.BaseMagnitude.GetValue();
		Badge.Reach = WeaponStats.TargetReach;

		TArray<FText> DamageTypes;
		for (const EDamageSource Source : Badge.Sources)
		{
			DamageTypes.Add(UAbilityTypesLibrary::GetDamageSourceText(Source));
		}
		FWeaponDetailsView& Details = NewDetails.AddDefaulted_GetRef();
		Details.Name = Weapon->GetDisplayName();
		Details.Damage = Badge.Damage;
		Details.DamageTypes = FText::Join(LOCTEXT("DamageTypeSeparator", " + "), DamageTypes);
		Details.TargetType = UAbilityTypesLibrary::GetTargetReachText(Badge.Reach);
		for (const UBattleEffect* Effect : Descriptor->GetEffects())
		{
			Details.Effects.Add(EffectBadge::FromEffect(Effect));
		}
		Details.Tooltip = Descriptor->GetEffectsTooltips(Unit);
	}
	UE_MVVM_SET_PROPERTY_VALUE(Weapons, NewWeapons);
	UE_MVVM_SET_PROPERTY_VALUE(WeaponDetails, NewDetails);
}

void UUnitViewModel::RefreshActState()
{
	UE_MVVM_SET_PROPERTY_VALUE(ActState, UnitActState::Resolve(Unit, TurnState));
}

void UUnitViewModel::RefreshAbilities()
{
	const UAbilityInventoryComponent* Inventory = Unit->GetAbilityInventory();

	TArray<TObjectPtr<UAbilityViewModel>> NewOptional;
	for (UUnitAbility* Ability : Inventory->GetOptionalAbilities())
	{
		NewOptional.Add(GetAbilityViewModel(Ability));
	}
	UE_MVVM_SET_PROPERTY_VALUE(OptionalAbilities, NewOptional);

	TArray<TObjectPtr<UAbilityViewModel>> NewSpellbook;
	for (UUnitAbility* Ability : Inventory->GetSpellbookAbilities())
	{
		NewSpellbook.Add(GetAbilityViewModel(Ability));
	}
	UE_MVVM_SET_PROPERTY_VALUE(Spellbook, NewSpellbook);

	// Uses restored at turn end raise no ability event; RefreshTurnEnded lands here
	for (const TPair<TObjectPtr<UUnitAbility>, TObjectPtr<UAbilityViewModel>>& Pair : AbilityViewModels)
	{
		Pair.Value->Refresh();
	}
}

UAbilityViewModel* UUnitViewModel::GetAbilityViewModel(UUnitAbility* Ability)
{
	checkf(Ability, TEXT("UUnitViewModel::GetAbilityViewModel: ability is null"));
	if (const TObjectPtr<UAbilityViewModel>* Existing = AbilityViewModels.Find(Ability))
	{
		return *Existing;
	}
	UAbilityViewModel* ViewModel = NewObject<UAbilityViewModel>(this);
	ViewModel->Bind(Ability, Unit->GetAbilityInventory());
	AbilityViewModels.Add(Ability, ViewModel);
	return ViewModel;
}

#undef LOCTEXT_NAMESPACE
