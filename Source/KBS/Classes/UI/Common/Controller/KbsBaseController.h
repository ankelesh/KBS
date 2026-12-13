#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "KbsBaseController.generated.h"

class UKbsHUD;

UCLASS()
class KBS_API AKbsBaseController : public APlayerController
{
	GENERATED_BODY()

protected:
	virtual void SetupInputComponent() override;

	// Null until the HUD is built
	virtual UKbsHUD* GetHud() const PURE_VIRTUAL(AKbsBaseController::GetHud, return nullptr;);

private:
	void HandleMenuKey();
};
