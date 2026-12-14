#include "UI/Common/Popups/GameMenuPopup.h"
#include "UI/Common/ViewModels/GameMenuViewModel.h"
#include "UI/Common/HUD/GameMenuDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "UI/Common/Widgets/AudioSettingsWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/WidgetSwitcher.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

void UGameMenuPopup::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	ResumeButton->OnClicked.AddDynamic(this, &UGameMenuPopup::OnResumeClicked);
	SettingsButton->OnClicked.AddDynamic(this, &UGameMenuPopup::OnSettingsClicked);
	ReturnButton->OnClicked.AddDynamic(this, &UGameMenuPopup::OnReturnClicked);
	QuitButton->OnClicked.AddDynamic(this, &UGameMenuPopup::OnQuitClicked);
	BackButton->OnClicked.AddDynamic(this, &UGameMenuPopup::OnBackClicked);
	AudioSettings->OnVolumeChanged.AddUObject(this, &UGameMenuPopup::HandleRowVolumeChanged);
}

void UGameMenuPopup::NativeDestruct()
{
	Bindings.Reset();
	Super::NativeDestruct();
}

void UGameMenuPopup::SetDefinition(const UGameMenuDefinition& Definition)
{
	const UTacticalHudTheme& Theme = Definition.GetTheme();
	Backdrop->SetBrush(Theme.GameMenu.BackdropBrush);
	CardFrame->SetBrush(Theme.PopupCardBrush);
	for (UButton* Button : {ResumeButton.Get(), SettingsButton.Get(), ReturnButton.Get(), QuitButton.Get(), BackButton.Get()})
	{
		Theme.GameMenu.ApplyTo(*Button);
	}

	const TPair<UTextBlock*, const FText*> Texts[] = {
		{TitleText, &Definition.Title},
		{ResumeLabel, &Definition.ResumeCaption},
		{SettingsLabel, &Definition.SettingsCaption},
		{ReturnLabel, &Definition.ReturnCaption},
		{QuitLabel, &Definition.QuitCaption},
		{SettingsTitleText, &Definition.SettingsTitle},
		{AudioSectionLabel, &Definition.AudioSection},
		{VideoSectionLabel, &Definition.VideoSection},
		{GameSectionLabel, &Definition.GameSection},
		{BackLabel, &Definition.BackCaption},
	};
	for (const TPair<UTextBlock*, const FText*>& Text : Texts)
	{
		Theme.PanelText.ApplyTo(*Text.Key);
		Text.Key->SetText(*Text.Value);
	}
	AudioSettings->SetDefinition(Definition);
}

void UGameMenuPopup::SetAudioViewModel(UAudioSettingsViewModel* InViewModel)
{
	AudioSettings->SetViewModel(InViewModel);
}

void UGameMenuPopup::HandleRowVolumeChanged(EKbsAudioChannel Channel, float Volume)
{
	OnVolumeChanged.Broadcast(Channel, Volume);
}

void UGameMenuPopup::SetViewModel(UGameMenuViewModel* InViewModel)
{
	checkf(InViewModel, TEXT("UGameMenuPopup: ViewModel is null"));
	Bindings.Reset();
	ViewModel = InViewModel;
	Bindings.Bind(ViewModel, UGameMenuViewModel::FFieldNotificationClassDescriptor::bCanReturnToPicker, this, &ThisClass::HandleCanReturnChanged);
}

void UGameMenuPopup::ShowMainPage()
{
	PageSwitcher->SetActiveWidget(MainPage);
}

FReply UGameMenuPopup::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		GoBack();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UGameMenuPopup::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		GoBack();
	}
	// Every click is swallowed: one reaching the viewport would take the keyboard focus away
	return FReply::Handled();
}

void UGameMenuPopup::HandleCanReturnChanged()
{
	ReturnButton->SetVisibility(ViewModel->GetCanReturnToPicker() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UGameMenuPopup::GoBack()
{
	if (PageSwitcher->GetActiveWidget() == SettingsPage)
	{
		ShowMainPage();
		// The focused Back button just got hidden
		SetKeyboardFocus();
		OnSettingsClosed.Broadcast();
		return;
	}
	OnResumeRequested.Broadcast();
}

void UGameMenuPopup::OnResumeClicked()
{
	OnResumeRequested.Broadcast();
}

void UGameMenuPopup::OnSettingsClicked()
{
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
	PageSwitcher->SetActiveWidget(SettingsPage);
	SetKeyboardFocus();
}

void UGameMenuPopup::OnReturnClicked()
{
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
	OnReturnRequested.Broadcast();
}

void UGameMenuPopup::OnQuitClicked()
{
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
	OnQuitRequested.Broadcast();
}

void UGameMenuPopup::OnBackClicked()
{
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
	GoBack();
}
