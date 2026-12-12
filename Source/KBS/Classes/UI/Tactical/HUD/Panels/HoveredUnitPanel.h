#pragma once

#include "CoreMinimal.h"
#include "UnitInfoPanel.h"
#include "HoveredUnitPanel.generated.h"

// Unit info of the last unit under the cursor
UCLASS(Blueprintable)
class KBS_API UHoveredUnitPanel : public UUnitInfoPanel
{
	GENERATED_BODY()

protected:
	virtual bool IsMirrored() const override { return true; }
	virtual UE::FieldNotification::FFieldId GetShownUnitField() const override;
	virtual UUnitViewModel* GetShownUnit(const UBattleViewModel& InBattle) const override;
};
