#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Audio/KbsAudioChannel.h"
#include "VolumeRowWidget.generated.h"

class UGameMenuDefinition;
class USlider;
class UTextBlock;

// Caption, slider and percentage of one audio channel
UCLASS(Abstract, Blueprintable)
class KBS_API UVolumeRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	TMulticastDelegate<void(EKbsAudioChannel, float)> OnVolumeChanged;

	// Set once after creation
	void Setup(EKbsAudioChannel InChannel, const UGameMenuDefinition& Definition);
	// Shows the value without reporting it back
	void SetVolume(float Volume);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> ChannelLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<USlider> VolumeSlider;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> ValueText;

private:
	void ShowValue(float Volume);

	UFUNCTION()
	void HandleSliderChanged(float Volume);

	EKbsAudioChannel Channel = EKbsAudioChannel::Master;
};
