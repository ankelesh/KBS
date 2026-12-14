#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Audio/KbsAudioChannel.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "GameMenuPopup.generated.h"

class UAudioSettingsViewModel;
class UAudioSettingsWidget;
class UBorder;
class UButton;
class UGameMenuDefinition;
class UGameMenuViewModel;
class UTextBlock;
class UWidgetSwitcher;

// Modal game menu: a main page and a settings page. Escape or right click goes one step back.
UCLASS(Blueprintable)
class KBS_API UGameMenuPopup : public UUserWidget
{
	GENERATED_BODY()

public:
	FSimpleMulticastDelegate OnResumeRequested;
	FSimpleMulticastDelegate OnReturnRequested;
	FSimpleMulticastDelegate OnQuitRequested;
	FSimpleMulticastDelegate OnSettingsClosed;
	TMulticastDelegate<void(EKbsAudioChannel, float)> OnVolumeChanged;

	// Texts and look; set once after creation
	void SetDefinition(const UGameMenuDefinition& Definition);
	void SetViewModel(UGameMenuViewModel* InViewModel);
	void SetAudioViewModel(UAudioSettingsViewModel* InViewModel);
	void ShowMainPage();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// Full-screen layer that swallows clicks outside the card
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UBorder> Backdrop;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UBorder> CardFrame;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UWidgetSwitcher> PageSwitcher;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UWidget> MainPage;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> TitleText;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UButton> ResumeButton;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> ResumeLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UButton> SettingsButton;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> SettingsLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UButton> ReturnButton;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> ReturnLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UButton> QuitButton;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> QuitLabel;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UWidget> SettingsPage;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> SettingsTitleText;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> AudioSectionLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UAudioSettingsWidget> AudioSettings;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> VideoSectionLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> GameSectionLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UButton> BackButton;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> BackLabel;

private:
	void HandleCanReturnChanged();
	void GoBack();
	void HandleRowVolumeChanged(EKbsAudioChannel Channel, float Volume);

	UFUNCTION()
	void OnResumeClicked();
	UFUNCTION()
	void OnSettingsClicked();
	UFUNCTION()
	void OnReturnClicked();
	UFUNCTION()
	void OnQuitClicked();
	UFUNCTION()
	void OnBackClicked();

	UPROPERTY(Transient)
	TObjectPtr<UGameMenuViewModel> ViewModel = nullptr;

	FViewModelBindings Bindings;
};
