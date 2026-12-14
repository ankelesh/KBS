#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Audio/KbsAudioChannel.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "AudioSettingsWidget.generated.h"

class UAudioSettingsViewModel;
class UGameMenuDefinition;
class UVerticalBox;
class UVolumeRowWidget;

// Audio section of the settings page: one volume row per channel
UCLASS(Abstract, Blueprintable)
class KBS_API UAudioSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	TMulticastDelegate<void(EKbsAudioChannel, float)> OnVolumeChanged;

	// Creates the rows; set once after creation, before the ViewModel
	void SetDefinition(const UGameMenuDefinition& Definition);
	void SetViewModel(UAudioSettingsViewModel* InViewModel);

protected:
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UVerticalBox> RowList;

	UPROPERTY(EditDefaultsOnly, Category = "Rows")
	TSubclassOf<UVolumeRowWidget> RowClass;

private:
	void HandleVolumesChanged();
	void HandleRowChanged(EKbsAudioChannel Channel, float Volume);

	// In channel order
	UPROPERTY(Transient)
	TArray<TObjectPtr<UVolumeRowWidget>> Rows;

	UPROPERTY(Transient)
	TObjectPtr<UAudioSettingsViewModel> ViewModel = nullptr;

	FViewModelBindings Bindings;
};
