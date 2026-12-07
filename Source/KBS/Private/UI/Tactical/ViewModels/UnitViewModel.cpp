#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Common/HUD/UnitActState.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/BattleEffects/BattleEffect.h"
#include "GameMechanics/Units/BattleEffects/BattleEffectComponent.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"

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
	for (const UBattleEffect* Effect : Unit->EffectManager->GetActiveEffects())
	{
		NewEffects.bPositive |= Effect->GetPolarity() == EEffectPolarity::Positive;
		NewEffects.bNegative |= Effect->GetPolarity() == EEffectPolarity::Negative;
	}
	UE_MVVM_SET_PROPERTY_VALUE(Effects, NewEffects);

	UE_MVVM_SET_PROPERTY_VALUE(bDefending, Stats.Status.IsDefending());
	UE_MVVM_SET_PROPERTY_VALUE(bHasWards, Stats.Defense.Wards.GetWards().Num() > 0);
	UE_MVVM_SET_PROPERTY_VALUE(FlankTurns, Stats.Status.FlankTurnsLeft());

	RefreshActState();
}

void UUnitViewModel::RefreshActState()
{
	UE_MVVM_SET_PROPERTY_VALUE(ActState, UnitActState::Resolve(Unit, TurnState));
}
