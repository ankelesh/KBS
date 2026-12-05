#include "UI/Picker/Controller/PickerPlayerController.h"
#include "UI/Picker/HUD/PickerHUD.h"

void APickerPlayerController::BeginPlay()
{
	Super::BeginPlay();
	checkf(PickerHUDClass, TEXT("APickerPlayerController: PickerHUDClass not set in Blueprint defaults"));

	bShowMouseCursor = true;
	SetInputMode(FInputModeUIOnly());

	PickerHUD = CreateWidget<UPickerHUD>(this, PickerHUDClass);
	PickerHUD->AddToViewport();
}
