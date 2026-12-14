#pragma once
#include "Blueprint/UserWidget.h"
#include "Audio/KbsAudioChannel.h"
#include "KbsHUD.generated.h"

class UAudioSettingsViewModel;
class UButton;
class UGameMenuDefinition;
class UGameMenuPopup;
class UGameMenuViewModel;
class UKbsAudioSubsystem;
class UTextBlock;

// Base of the screen HUDs: owns the game menu and the way modal popups take over input
UCLASS(Abstract, Blueprintable)
class KBS_API UKbsHUD : public UUserWidget
{
	GENERATED_BODY()

public:
	// Does nothing while another modal popup is open
	void OpenMenu();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

	void CloseMenu();

	virtual bool CanOpenMenu() const { return true; }
	// Shows the popup and hands it the input
	virtual void ShowPopup(UUserWidget* PopupWidget);
	// Collapses the popup and returns the input to the game
	virtual void HidePopup(UUserWidget* PopupWidget);

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> MenuButton;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> MenuButtonLabel;

	UPROPERTY(EditDefaultsOnly, Category = "Popups")
	TSubclassOf<UGameMenuPopup> GameMenuClass;

	UPROPERTY(EditDefaultsOnly, Category = "Visual")
	TObjectPtr<UGameMenuDefinition> GameMenuDefinition;

private:
	static constexpr int32 GameMenuZOrder = 20;

	UFUNCTION()
	void OnMenuButtonClicked();

	const UGameMenuDefinition& GetGameMenuDefinition() const;
	void CreateGameMenu();
	void ReturnToPicker();
	void QuitGame();
	void SetVolume(EKbsAudioChannel Channel, float Volume);
	void SaveVolumes();
	// Copies the stored volumes into the ViewModel
	void SyncAudioViewModel();
	UKbsAudioSubsystem& GetAudio() const;

	// Lives in the viewport, not in the HUD tree; created on first use and removed in NativeDestruct
	UPROPERTY(Transient)
	TObjectPtr<UGameMenuPopup> GameMenu = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UGameMenuViewModel> GameMenuViewModel = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAudioSettingsViewModel> AudioViewModel = nullptr;
};
