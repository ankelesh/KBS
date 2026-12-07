#pragma once

#include "CoreMinimal.h"

class UAbilityViewModel;
class UUnitViewModel;

// Player asked for a unit's details (right-click on a unit in a HUD list); the HUD opens the popup
DECLARE_MULTICAST_DELEGATE_OneParam(FOnUnitDetailsRequested, UUnitViewModel*);

// Player picked an ability (slot click, spellbook choice); the HUD turns it into a turn command
DECLARE_MULTICAST_DELEGATE_OneParam(FOnAbilityRequested, UAbilityViewModel*);

// Player asked to open the unit's spellbook
DECLARE_MULTICAST_DELEGATE_OneParam(FOnSpellbookRequested, UUnitViewModel*);
