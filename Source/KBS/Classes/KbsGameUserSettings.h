#pragma once
#include "CoreMinimal.h"
#include "Audio/KbsAudioChannel.h"
#include "GameFramework/GameUserSettings.h"
#include "KbsGameUserSettings.generated.h"

// Per-user settings, stored in GameUserSettings.ini. Named in DefaultEngine.ini.
UCLASS()
class KBS_API UKbsGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()
public:
	// Linear gain, 0..1. The file is user-editable, hence the clamp on the way out.
	float GetVolume(EKbsAudioChannel Channel) const
	{
		const float* Volume = Volumes.Find(Channel);
		return Volume ? FMath::Clamp(*Volume, 0.f, 1.f) : GetDefaultVolume(Channel);
	}

	void SetVolume(EKbsAudioChannel Channel, float Volume) { Volumes.Add(Channel, FMath::Clamp(Volume, 0.f, 1.f)); }

	virtual void SetToDefaults() override
	{
		Super::SetToDefaults();
		Volumes.Reset();
	}

private:
	// Master stays open so the player has one slider with nothing taken off.
	static float GetDefaultVolume(EKbsAudioChannel Channel)
	{
		return Channel == EKbsAudioChannel::Master ? 1.f : 0.3f;
	}

	// A missing channel is at its default volume
	UPROPERTY(Config)
	TMap<EKbsAudioChannel, float> Volumes;
};
