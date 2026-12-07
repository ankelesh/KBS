#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "GameplayTypes/TeamConstants.h"
#include "BattleViewModel.generated.h"

class UUnitViewModel;

// Battle-wide HUD state
UCLASS()
class KBS_API UBattleViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	// Fixed for the battle; set before any view reads it
	ETeamSide GetPlayerSide() const { return PlayerSide; }
	void SetPlayerSide(const ETeamSide InPlayerSide) { PlayerSide = InPlayerSide; }

	int32 GetRound() const { return Round; }
	void SetRound(const int32 InRound) { UE_MVVM_SET_PROPERTY_VALUE(Round, InRound); }

	// Null until the first turn starts
	UUnitViewModel* GetCurrentUnit() const { return CurrentUnit; }
	void SetCurrentUnit(UUnitViewModel* InCurrentUnit) { UE_MVVM_SET_PROPERTY_VALUE(CurrentUnit, InCurrentUnit); }

	// Last unit under the cursor; null until one is hovered
	UUnitViewModel* GetHoveredUnit() const { return HoveredUnit; }
	void SetHoveredUnit(UUnitViewModel* InHoveredUnit) { UE_MVVM_SET_PROPERTY_VALUE(HoveredUnit, InHoveredUnit); }

private:
	ETeamSide PlayerSide = ETeamSide::Attacker;

	UPROPERTY(FieldNotify, Getter, Setter)
	int32 Round = 0;

	UPROPERTY(FieldNotify)
	TObjectPtr<UUnitViewModel> CurrentUnit = nullptr;

	UPROPERTY(FieldNotify)
	TObjectPtr<UUnitViewModel> HoveredUnit = nullptr;
};
