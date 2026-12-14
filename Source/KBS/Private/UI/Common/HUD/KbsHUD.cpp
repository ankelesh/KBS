#include "UI/Common/HUD/KbsHUD.h"
#include "UI/Common/Popups/GameMenuPopup.h"
#include "UI/Common/ViewModels/GameMenuViewModel.h"
#include "UI/Common/ViewModels/AudioSettingsViewModel.h"
#include "UI/Common/HUD/GameMenuDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "KbsGameInstance.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

void UKbsHUD::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	MenuButton->OnClicked.AddDynamic(this, &UKbsHUD::OnMenuButtonClicked);

	const UGameMenuDefinition& Definition = GetGameMenuDefinition();
	Definition.GetTheme().GameMenu.ApplyTo(*MenuButton);
	Definition.GetTheme().PanelText.ApplyTo(*MenuButtonLabel);
	MenuButtonLabel->SetText(Definition.MenuButtonCaption);
}

const UGameMenuDefinition& UKbsHUD::GetGameMenuDefinition() const
{
	checkf(GameMenuDefinition, TEXT("GameMenuDefinition is not set in HUD Blueprint"));
	return *GameMenuDefinition;
}

void UKbsHUD::NativeDestruct()
{
	if (GameMenu)
	{
		GameMenu->RemoveFromParent();
		GameMenu = nullptr;
	}
	Super::NativeDestruct();
}

void UKbsHUD::OpenMenu()
{
	if (!CanOpenMenu())
	{
		return;
	}
	if (!GameMenu)
	{
		CreateGameMenu();
	}
	GameMenuViewModel->SetCanReturnToPicker(GetGameInstance<UKbsGameInstance>()->HasPendingBattle());
	SyncAudioViewModel();
	GameMenu->ShowMainPage();
	ShowPopup(GameMenu);
}

void UKbsHUD::CloseMenu()
{
	if (GameMenu && GameMenu->GetVisibility() == ESlateVisibility::Visible)
	{
		SaveVolumes();
		HidePopup(GameMenu);
	}
}

void UKbsHUD::CreateGameMenu()
{
	checkf(GameMenuClass, TEXT("GameMenuClass is not set in HUD Blueprint"));
	GameMenu = CreateWidget<UGameMenuPopup>(GetOwningPlayer(), GameMenuClass);
	GameMenu->AddToViewport(GameMenuZOrder);
	GameMenu->SetDefinition(GetGameMenuDefinition());
	GameMenuViewModel = NewObject<UGameMenuViewModel>(this);
	GameMenu->SetViewModel(GameMenuViewModel);
	AudioViewModel = NewObject<UAudioSettingsViewModel>(this);
	SyncAudioViewModel();
	GameMenu->SetAudioViewModel(AudioViewModel);
	GameMenu->OnVolumeChanged.AddUObject(this, &UKbsHUD::SetVolume);
	GameMenu->OnSettingsClosed.AddUObject(this, &UKbsHUD::SaveVolumes);
	GameMenu->OnResumeRequested.AddUObject(this, &UKbsHUD::CloseMenu);
	GameMenu->OnReturnRequested.AddUObject(this, &UKbsHUD::ReturnToPicker);
	GameMenu->OnQuitRequested.AddUObject(this, &UKbsHUD::QuitGame);
}

void UKbsHUD::ShowPopup(UUserWidget* PopupWidget)
{
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_POPUP_OPEN);
	PopupWidget->SetVisibility(ESlateVisibility::Visible);
	PopupWidget->SetKeyboardFocus();

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(PopupWidget->TakeWidget());
	APlayerController* PC = GetOwningPlayer();
	PC->SetInputMode(InputMode);
	PC->bShowMouseCursor = true;
}

void UKbsHUD::HidePopup(UUserWidget* PopupWidget)
{
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_POPUP_CLOSE);
	PopupWidget->SetVisibility(ESlateVisibility::Collapsed);

	APlayerController* PC = GetOwningPlayer();
	PC->SetInputMode(FInputModeGameAndUI());
	PC->bShowMouseCursor = true;
	// Key bindings need the focus back on the viewport
	UWidgetBlueprintLibrary::SetFocusToGameViewport();
}

void UKbsHUD::OnMenuButtonClicked()
{
	OpenMenu();
}

void UKbsHUD::ReturnToPicker()
{
	GetGameInstance<UKbsGameInstance>()->ReturnFromBattle();
}

void UKbsHUD::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UKbsHUD::SetVolume(EKbsAudioChannel Channel, float Volume)
{
	GetAudio().SetVolume(Channel, Volume);
	SyncAudioViewModel();
}

void UKbsHUD::SaveVolumes()
{
	GetAudio().SaveVolumes();
}

void UKbsHUD::SyncAudioViewModel()
{
	TArray<float> Volumes;
	for (int32 Index = 0; Index < static_cast<int32>(EKbsAudioChannel::Count); ++Index)
	{
		Volumes.Add(GetAudio().GetVolume(static_cast<EKbsAudioChannel>(Index)));
	}
	AudioViewModel->SetVolumes(Volumes);
}

UKbsAudioSubsystem& UKbsHUD::GetAudio() const
{
	return *GetGameInstance()->GetSubsystem<UKbsAudioSubsystem>();
}
