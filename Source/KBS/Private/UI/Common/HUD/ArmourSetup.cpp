#include "UI/Common/HUD/ArmourSetup.h"
#include "GameMechanics/Units/Stats/UnitDefenseStats.h"

namespace
{
	FArmourShieldSetup MakeShield(const FUnitDefenseStats& Defense, const EDamageSource Source)
	{
		FArmourShieldSetup Shield;
		Shield.Source = Source;
		Shield.ArmourPercent = Defense.Armour.GetValue(Source);
		Shield.bWard = Defense.Wards.HasWardFor(Source);
		Shield.bImmune = Defense.Immunities.IsImmuneTo(Source);
		return Shield;
	}
}

TArray<FArmourShieldSetup> ArmourSetup::FromDefense(const FUnitDefenseStats& Defense, const FArmourStyle& Style)
{
	TArray<FArmourShieldSetup> Shields;
	Shields.Reserve(Style.SlotOrder.Num());
	for (const EDamageSource Source : Style.SlotOrder)
	{
		Shields.Add(MakeShield(Defense, Source));
	}
	return Shields;
}

TArray<FArmourShieldSetup> ArmourSetup::AllSources(const FUnitDefenseStats& Defense)
{
	TArray<FArmourShieldSetup> Shields;
	for (uint8 Value = static_cast<uint8>(EDamageSource::Physical); Value <= static_cast<uint8>(EDamageSource::Mind); ++Value)
	{
		Shields.Add(MakeShield(Defense, static_cast<EDamageSource>(Value)));
	}
	return Shields;
}

TArray<FArmourShieldSetup> ArmourSetup::Arrange(const TArray<FArmourShieldSetup>& All, const FArmourStyle& Style)
{
	TArray<FArmourShieldSetup> Shields;
	Shields.Reserve(Style.SlotOrder.Num());
	for (const EDamageSource Source : Style.SlotOrder)
	{
		const FArmourShieldSetup* Shield = All.FindByPredicate([Source](const FArmourShieldSetup& Entry) { return Entry.Source == Source; });
		checkf(Shield, TEXT("ArmourSetup::Arrange: no shield for source %d"), static_cast<int32>(Source));
		Shields.Add(*Shield);
	}
	return Shields;
}
