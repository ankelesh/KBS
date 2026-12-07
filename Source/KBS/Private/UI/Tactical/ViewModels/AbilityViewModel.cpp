#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "GameMechanics/Units/Abilities/AbilityDisplayData.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"
#include "GameMechanics/Units/Abilities/AbilityInventoryComponent.h"

void UAbilityViewModel::Bind(UUnitAbility* InAbility, const UAbilityInventoryComponent* InInventory)
{
	checkf(InAbility, TEXT("UAbilityViewModel::Bind: ability is null"));
	checkf(InInventory, TEXT("UAbilityViewModel::Bind: inventory is null"));
	checkf(!Ability, TEXT("UAbilityViewModel::Bind: already bound to %s"), *Ability->GetName());

	Ability = InAbility;
	Inventory = InInventory;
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
	UE_MVVM_SET_PROPERTY_VALUE(bAvailable, Inventory->IsAbilityAvailable(Ability));
}

void UAbilityViewModel::HandleAvailabilityChanged(const UUnitAbility*, bool) { Refresh(); }
void UAbilityViewModel::HandleUsed(int32, bool) { Refresh(); }
