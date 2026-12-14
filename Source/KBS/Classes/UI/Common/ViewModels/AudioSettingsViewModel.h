#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "Audio/KbsAudioChannel.h"
#include "AudioSettingsViewModel.generated.h"

// Player volumes as shown by the settings page; owned by the HUD that opens the menu
UCLASS()
class KBS_API UAudioSettingsViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	// Indexed by EKbsAudioChannel, 0..1
	const TArray<float>& GetVolumes() const { return Volumes; }
	void SetVolumes(const TArray<float>& InVolumes) { UE_MVVM_SET_PROPERTY_VALUE(Volumes, InVolumes); }

private:
	UPROPERTY(FieldNotify, Getter = "GetVolumes", Setter = "SetVolumes")
	TArray<float> Volumes;
};
