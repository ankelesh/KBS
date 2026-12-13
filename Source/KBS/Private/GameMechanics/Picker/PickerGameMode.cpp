#include "GameMechanics/Picker/PickerGameMode.h"
#include "Audio/KbsAudioSubsystem.h"
#include "UI/Picker/Controller/PickerPlayerController.h"

APickerGameMode::APickerGameMode()
{
	PlayerControllerClass = APickerPlayerController::StaticClass();
	DefaultPawnClass = nullptr;
}

void APickerGameMode::BeginPlay()
{
	Super::BeginPlay();
	GetGameInstance()->GetSubsystem<UKbsAudioSubsystem>()->SetScene(AudioScene);
}
