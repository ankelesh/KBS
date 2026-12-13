#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "GameMenuViewModel.generated.h"

// State of the game menu; owned by the HUD that opens it
UCLASS()
class KBS_API UGameMenuViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	bool GetCanReturnToPicker() const { return bCanReturnToPicker; }
	void SetCanReturnToPicker(const bool bInCanReturn) { UE_MVVM_SET_PROPERTY_VALUE(bCanReturnToPicker, bInCanReturn); }

private:
	UPROPERTY(FieldNotify, Getter = "GetCanReturnToPicker", Setter = "SetCanReturnToPicker")
	bool bCanReturnToPicker = false;
};
