#pragma once
#include "CoreMinimal.h"
#include "Audio/KbsAudioChannel.h"
#include "Audio/KbsSoundSet.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KbsAudioSubsystem.generated.h"

class UAudioComponent;
class UAudioSceneDefinition;
class USoundControlBus;
class USoundControlBusMix;
struct FActorsInitializedParams;

// Lives across level transitions: owns the music, the stingers and the merged sound sets.
UCLASS()
class KBS_API UKbsAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// 2D and survives OpenLevel, so a button may leave the level right after the click.
	void PlayUI(FGameplayTag Tag);
	static void PlayUI(const UObject* WorldContext, FGameplayTag Tag);

	// 2D; ducks the mix while it plays and replaces a stinger still playing.
	void PlayStinger(FGameplayTag Tag);
	bool IsStingerPlaying() const { return Stinger != nullptr; }

	// Crossfades to the scene; the current one keeps playing. Null fades to silence.
	void SetScene(UAudioSceneDefinition* Scene);

	// Null means silence, logged once per tag.
	USoundBase* FindSound(TConstArrayView<const UKbsSoundSet*> Chain, FGameplayTag Tag);

	const UKbsSoundSet& GetDefaultUnitSounds() const { return *DefaultUnitSounds; }

	float GetVolume(EKbsAudioChannel Channel) const;
	// Heard at once, persisted by SaveVolumes.
	void SetVolume(EKbsAudioChannel Channel, float Volume);
	void SaveVolumes();

private:
	void HandleWorldInitialized(const FActorsInitializedParams& Params);
	// Writes the stored volumes into UserBusMix.
	void ApplyVolumes(const UWorld* World);
	void HandleStingerFinished(UAudioComponent* Component);
	void StopStinger();
	// Null without an audio device.
	UAudioComponent* CreatePersistent(USoundBase* Sound) const;
	UAudioComponent* FadeInPersistent(USoundBase* Sound, float FadeSeconds) const;

	UPROPERTY(Transient)
	TObjectPtr<UKbsSoundSet> UISounds;

	UPROPERTY(Transient)
	TObjectPtr<UKbsSoundSet> DefaultUnitSounds;

	UPROPERTY(Transient)
	TObjectPtr<USoundControlBusMix> UserBusMix;

	UPROPERTY(Transient)
	TObjectPtr<USoundControlBusMix> StingerDuckMix;

	// Indexed by EKbsAudioChannel.
	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundControlBus>> ChannelBuses;

	// Filled on first lookup.
	UPROPERTY(Transient)
	TMap<TObjectPtr<const UKbsSoundSet>, FKbsSoundMap> MergedSets;

	UPROPERTY(Transient)
	TObjectPtr<UAudioSceneDefinition> CurrentScene;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Music;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Ambience;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Stinger;

	TSet<FGameplayTag> LoggedMissing;
	FDelegateHandle WorldInitializedHandle;
};
