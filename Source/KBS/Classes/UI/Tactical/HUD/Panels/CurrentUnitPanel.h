#pragma once

#include "CoreMinimal.h"
#include "UnitInfoPanel.h"
#include "CurrentUnitPanel.generated.h"

// Unit info of whoever's turn it is
UCLASS(Blueprintable)
class KBS_API UCurrentUnitPanel : public UUnitInfoPanel
{
	GENERATED_BODY()

protected:
	virtual UE::FieldNotification::FFieldId GetShownUnitField() const override;
	virtual UUnitViewModel* GetShownUnit(const UBattleViewModel& InBattle) const override;
};
