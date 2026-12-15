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
	UAudioSettingsViewModel()
	{
		Volumes.SetNumZeroed(static_cast<int32>(EKbsAudioChannel::Count));
	}

	// Indexed by EKbsAudioChannel, 0..1
	const TArray<float>& GetVolumes() const { return Volumes; }

	// Writes the slot in place: the buffer is sized once, so a slider drag never allocates.
	void SetVolume(EKbsAudioChannel Channel, float Volume)
	{
		float& Slot = Volumes[static_cast<int32>(Channel)];
		if (Slot != Volume)
		{
			Slot = Volume;
			UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(Volumes);
		}
	}

private:
	UPROPERTY(FieldNotify, Getter = "GetVolumes")
	TArray<float> Volumes;
};
