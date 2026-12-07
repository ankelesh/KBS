#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "GameplayTypes/TeamConstants.h"
#include "BattleViewModel.generated.h"

class UUnitViewModel;

USTRUCT()
struct FBattleResultView
{
	GENERATED_BODY()

	UPROPERTY()
	bool bOver = false;
	UPROPERTY()
	bool bDraw = false;
	// Valid unless the battle ended in a draw
	UPROPERTY()
	ETeamSide WinnerSide = ETeamSide::Attacker;
	UPROPERTY()
	bool bPlayerWon = false;

	bool operator==(const FBattleResultView&) const = default;
};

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

	// Last unit under the cursor; null until one is hovered, then never cleared
	UUnitViewModel* GetHoveredUnit() const { return HoveredUnit; }
	void SetHoveredUnit(UUnitViewModel* InHoveredUnit) { UE_MVVM_SET_PROPERTY_VALUE(HoveredUnit, InHoveredUnit); }

	// bOver is false while the battle runs
	const FBattleResultView& GetResult() const { return Result; }
	void SetResult(const FBattleResultView& InResult) { UE_MVVM_SET_PROPERTY_VALUE(Result, InResult); }

private:
	ETeamSide PlayerSide = ETeamSide::Attacker;

	UPROPERTY(FieldNotify, Getter, Setter)
	int32 Round = 0;

	UPROPERTY(FieldNotify, Getter, Setter)
	TObjectPtr<UUnitViewModel> CurrentUnit = nullptr;

	UPROPERTY(FieldNotify, Getter, Setter)
	TObjectPtr<UUnitViewModel> HoveredUnit = nullptr;

	UPROPERTY(FieldNotify, Getter, Setter)
	FBattleResultView Result;
};
