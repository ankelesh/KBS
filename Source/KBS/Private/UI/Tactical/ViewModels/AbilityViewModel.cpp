#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "GameMechanics/Units/Abilities/AbilityDisplayData.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"

void UAbilityViewModel::Bind(UUnitAbility* InAbility)
{
	checkf(InAbility, TEXT("UAbilityViewModel::Bind: ability is null"));
	checkf(!Ability, TEXT("UAbilityViewModel::Bind: already bound to %s"), *Ability->GetName());

	Ability = InAbility;
	const FAbilityDisplayData DisplayData = Ability->GetAbilityDisplayData();
	Name = DisplayData.AbilityName;
	Icon = DisplayData.Icon;
	Description = DisplayData.Description;
	TargetingInfo = DisplayData.TargetingInfo;

	Ability->OnAbilityAvailabilityChange.AddDynamic(this, &UAbilityViewModel::HandleAvailabilityChanged);
	Ability->OnAbilityUsed.AddDynamic(this, &UAbilityViewModel::HandleUsed);
	Refresh();
}

void UAbilityViewModel::Refresh()
{
	FAbilityUsesView NewUses;
	NewUses.Remaining = Ability->GetRemainingUses();
	NewUses.Maximum = Ability->GetAbilityDisplayData().MaxUses;
	NewUses.bShown = Ability->HasExplicitUses();
	UE_MVVM_SET_PROPERTY_VALUE(Uses, NewUses);
	UE_MVVM_SET_PROPERTY_VALUE(bAvailable, Ability->CanExecute());
}

void UAbilityViewModel::HandleAvailabilityChanged(const UUnitAbility*, bool) { Refresh(); }
void UAbilityViewModel::HandleUsed(int32, bool) { Refresh(); }
