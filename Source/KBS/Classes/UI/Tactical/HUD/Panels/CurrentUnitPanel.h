#pragma once

#include "CoreMinimal.h"
#include "UnitInfoPanel.h"
#include "CurrentUnitPanel.generated.h"

// Unit info of whoever's turn it is; follows the turn subsystem
UCLASS(Blueprintable)
class KBS_API UCurrentUnitPanel : public UUnitInfoPanel
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void HandleTurnStarted(AUnit* Unit) override;
};
