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

TArray<FArmourShieldSetup> ArmourSetup::AllSources(const FUnitDefenseStats& Defense)
{
	const UEnum* Sources = StaticEnum<EDamageSource>();
	TArray<FArmourShieldSetup> Shields;
	// NumEnums includes the generated _MAX entry
	for (int32 Index = 0; Index < Sources->NumEnums() - 1; ++Index)
	{
		const EDamageSource Source = static_cast<EDamageSource>(Sources->GetValueByIndex(Index));
		if (Source != EDamageSource::None)
		{
			Shields.Add(MakeShield(Defense, Source));
		}
	}
	return Shields;
}

TArray<FArmourShieldSetup> ArmourSetup::Arrange(const TArray<FArmourShieldSetup>& All, const FArmourConfig& Config)
{
	TArray<FArmourShieldSetup> Shields;
	Shields.Reserve(Config.SlotOrder.Num());
	for (const EDamageSource Source : Config.SlotOrder)
	{
		const FArmourShieldSetup* Shield = All.FindByPredicate([Source](const FArmourShieldSetup& Entry) { return Entry.Source == Source; });
		checkf(Shield, TEXT("ArmourSetup::Arrange: no shield for source %d"), static_cast<int32>(Source));
		Shields.Add(*Shield);
	}
	return Shields;
}
