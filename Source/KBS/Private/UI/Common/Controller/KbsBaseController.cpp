#include "UI/Common/Controller/KbsBaseController.h"
#include "UI/Common/HUD/KbsHUD.h"
#include "Components/InputComponent.h"

void AKbsBaseController::SetupInputComponent()
{
	Super::SetupInputComponent();
	// Only opens: while the menu is up it takes the input and handles Escape itself
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AKbsBaseController::HandleMenuKey);
}

void AKbsBaseController::HandleMenuKey()
{
	if (UKbsHUD* Hud = GetHud())
	{
		Hud->OpenMenu();
	}
}
