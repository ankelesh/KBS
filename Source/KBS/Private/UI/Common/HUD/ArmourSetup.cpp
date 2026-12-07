#include "UI/Common/HUD/ArmourSetup.h"
#include "GameMechanics/Units/Stats/UnitDefenseStats.h"

TArray<FArmourShieldSetup> ArmourSetup::FromDefense(const FUnitDefenseStats& Defense, const FArmourStyle& Style)
{
	TArray<FArmourShieldSetup> Shields;
	Shields.Reserve(Style.SlotOrder.Num());
	for (const EDamageSource Source : Style.SlotOrder)
	{
		FArmourShieldSetup& Shield = Shields.AddDefaulted_GetRef();
		Shield.Source = Source;
		Shield.ArmourPercent = Defense.Armour.GetValue(Source);
		Shield.bWard = Defense.Wards.HasWardFor(Source);
		Shield.bImmune = Defense.Immunities.IsImmuneTo(Source);
	}
	return Shields;
}
