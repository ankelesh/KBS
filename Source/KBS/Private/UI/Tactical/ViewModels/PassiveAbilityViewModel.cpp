#include "UI/Tactical/ViewModels/PassiveAbilityViewModel.h"
#include "GameMechanics/Units/Abilities/AbilityDisplayData.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"

void UPassiveAbilityViewModel::Bind(UUnitAbility* InAbility)
{
	checkf(InAbility, TEXT("UPassiveAbilityViewModel::Bind: ability is null"));
	checkf(!Ability, TEXT("UPassiveAbilityViewModel::Bind: already bound to %s"), *Ability->GetName());

	// Key kept from UUnitViewModel, where the tooltip was built before
	static const FTextFormat TooltipFormat(NSLOCTEXT("UnitViewModel", "PassiveTooltip", "{0}\n{1}"));
	Ability = InAbility;
	const FAbilityDisplayData DisplayData = Ability->GetAbilityDisplayData();
	Icon = DisplayData.Icon;
	Tooltip = FText::Format(TooltipFormat, DisplayData.AbilityName, DisplayData.Description);

	Ability->OnTriggered.AddUObject(this, &UPassiveAbilityViewModel::HandleTriggered);
}

void UPassiveAbilityViewModel::HandleTriggered()
{
	UE_MVVM_SET_PROPERTY_VALUE(ProcCount, ProcCount + 1);
}
