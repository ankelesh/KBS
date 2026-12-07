#pragma once

#include "CoreMinimal.h"

class UUnitViewModel;

// Player asked for a unit's details (right-click on a unit in a HUD list); the HUD opens the popup
DECLARE_MULTICAST_DELEGATE_OneParam(FOnUnitDetailsRequested, UUnitViewModel*);
