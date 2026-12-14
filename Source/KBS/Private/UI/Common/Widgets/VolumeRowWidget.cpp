#include "UI/Common/Widgets/VolumeRowWidget.h"
#include "UI/Common/HUD/GameMenuDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"

void UVolumeRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	VolumeSlider->OnValueChanged.AddDynamic(this, &UVolumeRowWidget::HandleSliderChanged);
}

void UVolumeRowWidget::Setup(EKbsAudioChannel InChannel, const UGameMenuDefinition& Definition)
{
	Channel = InChannel;
	const UTacticalHudTheme& Theme = Definition.GetTheme();
	Theme.PanelText.ApplyTo(*ChannelLabel);
	Theme.PanelText.ApplyTo(*ValueText);
	Theme.GameMenu.ApplyTo(*VolumeSlider);
	ChannelLabel->SetText(Definition.GetChannelCaption(InChannel));
}

void UVolumeRowWidget::SetVolume(float Volume)
{
	VolumeSlider->SetValue(Volume);
	ShowValue(Volume);
}

void UVolumeRowWidget::ShowValue(float Volume)
{
	ValueText->SetText(FText::AsPercent(Volume));
}

void UVolumeRowWidget::HandleSliderChanged(float Volume)
{
	ShowValue(Volume);
	OnVolumeChanged.Broadcast(Channel, Volume);
}
