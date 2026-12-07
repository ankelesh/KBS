#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "BattleViewModel.generated.h"

// Battle-wide HUD state
UCLASS()
class KBS_API UBattleViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	int32 GetRound() const { return Round; }
	void SetRound(const int32 InRound) { UE_MVVM_SET_PROPERTY_VALUE(Round, InRound); }

private:
	UPROPERTY(FieldNotify, Getter, Setter)
	int32 Round = 0;
};
