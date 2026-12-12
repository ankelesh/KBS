#pragma once

#include "CoreMinimal.h"

class UHudVisualDefinition;
class UTacticalHudTheme;
class UTacHudViewModelSubsystem;

// Everything a HUD panel may depend on; panels never fetch gameplay subsystems themselves
struct FTacticalHudContext
{
	const UHudVisualDefinition* Visual = nullptr;
	const UTacticalHudTheme* Theme = nullptr;
	UTacHudViewModelSubsystem* ViewModels = nullptr;
};
