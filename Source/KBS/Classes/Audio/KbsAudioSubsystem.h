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
	// Silences the scene's music until the stinger now playing, or its replacement, has finished.
	void HoldMusicForStinger();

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
	void HandleWorldBeginTearDown(UWorld* World);
	// Null between game worlds.
	UWorld* GetActiveWorld() const { return ActiveWorld.Get(); }
	// Writes the stored volumes into UserBusMix.
	void ApplyVolumes(const UWorld* World);
	void HandleStingerFinished(UAudioComponent* Component);
	void StopStinger();
	// Null without an audio device or an active world; the sound is dropped.
	UAudioComponent* CreatePersistent(USoundBase* Sound) const;
	UAudioComponent* FadeInPersistent(USoundBase* Sound, float FadeSeconds) const;

	UPROPERTY(Transient)
	TObjectPtr<UKbsSoundSet> UISounds;

	UPROPERTY(Transient)
	TObjectPtr<UKbsSoundSet> DefaultUnitSounds;

	UPROPERTY(Transient)
	TObjectPtr<USoundControlBusMix> UserBusMix;

	// Ducking: an Audio Modulation mix that lowers other channels while a stinger plays. Activated in PlayStinger,
	// deactivated in HandleStingerFinished. Known gap: if a stinger ends while no world is active (map travel),
	// the deactivate is skipped and the duck may stay on in the next world. Symptom: music/ambience stay quiet
	// after a stinger. Fix if seen: remember that the duck is on and deactivate it when the next world initializes.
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

	bool bMusicHeld = false;

	TSet<FGameplayTag> LoggedMissing;
	FDelegateHandle WorldInitializedHandle;
	FDelegateHandle WorldTearDownHandle;
	TWeakObjectPtr<UWorld> ActiveWorld;
};
