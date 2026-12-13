#include "UI/Picker/Controller/PickerPlayerController.h"
#include "UI/Picker/HUD/PickerHUD.h"

void APickerPlayerController::BeginPlay()
{
	Super::BeginPlay();
	checkf(PickerHUDClass, TEXT("APickerPlayerController: PickerHUDClass not set in Blueprint defaults"));

	bShowMouseCursor = true;
	// Not UI-only, so the menu key reaches the controller
	SetInputMode(FInputModeGameAndUI());

	PickerHUD = CreateWidget<UPickerHUD>(this, PickerHUDClass);
	PickerHUD->AddToViewport();
}

UKbsHUD* APickerPlayerController::GetHud() const
{
	return PickerHUD;
}
