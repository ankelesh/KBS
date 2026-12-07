#pragma once

#include "CoreMinimal.h"

class UHudVisualDefinition;
class UTacHudViewModelSubsystem;

// Everything a HUD panel may depend on; panels never fetch gameplay subsystems themselves
struct FTacticalHudContext
{
	const UHudVisualDefinition* Visual = nullptr;
	UTacHudViewModelSubsystem* ViewModels = nullptr;
};
