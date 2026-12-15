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
	// Writes only after a change; also runs on Deinitialize.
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
	void DropStinger();
	// Lifts the duck and restores music held for the stinger.
	void ReleaseStinger();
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
	// deactivated in ReleaseStinger and on world teardown.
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
	bool bVolumesDirty = false;

#if !UE_BUILD_SHIPPING
	TSet<FGameplayTag> LoggedMissing;
#endif
	FDelegateHandle WorldInitializedHandle;
	FDelegateHandle WorldTearDownHandle;
	TWeakObjectPtr<UWorld> ActiveWorld;
};
