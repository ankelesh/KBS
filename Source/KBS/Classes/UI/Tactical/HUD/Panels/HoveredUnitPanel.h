#pragma once

#include "CoreMinimal.h"
#include "UnitInfoPanel.h"
#include "HoveredUnitPanel.generated.h"

// Unit info of the unit under the cursor
UCLASS(Blueprintable)
class KBS_API UHoveredUnitPanel : public UUnitInfoPanel
{
	GENERATED_BODY()

public:
	// Reinits if different from the shown unit; null clears
	UFUNCTION(BlueprintCallable, Category = "Hovered Unit Panel")
	void SetHoveredUnit(AUnit* Unit);
};
