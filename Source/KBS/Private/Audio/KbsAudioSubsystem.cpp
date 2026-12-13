#include "Audio/KbsAudioSubsystem.h"
#include "Audio/AudioSceneDefinition.h"
#include "Audio/KbsAudioLog.h"
#include "Audio/KbsAudioSettings.h"
#include "AudioModulationStatics.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "SoundControlBusMix.h"

namespace
{
	template <typename T>
	T* LoadRequired(const TSoftObjectPtr<T>& Asset, const TCHAR* SettingName)
	{
		T* Loaded = Asset.LoadSynchronous();
		checkf(Loaded, TEXT("Project Settings > KBS Audio: %s is not set"), SettingName);
		return Loaded;
	}
}

void UKbsAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UKbsAudioSettings* Settings = GetDefault<UKbsAudioSettings>();
	UISounds = LoadRequired(Settings->UISounds, TEXT("UISounds"));
	DefaultUnitSounds = LoadRequired(Settings->DefaultUnitSounds, TEXT("DefaultUnitSounds"));
	UserBusMix = LoadRequired(Settings->UserBusMix, TEXT("UserBusMix"));
	StingerDuckMix = LoadRequired(Settings->StingerDuckMix, TEXT("StingerDuckMix"));

	// A bus mix needs a world, and there is none yet.
	WorldInitializedHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(
		this, &UKbsAudioSubsystem::HandleWorldInitialized);
}

void UKbsAudioSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldInitializedHandle);
	Super::Deinitialize();
}

void UKbsAudioSubsystem::HandleWorldInitialized(const FActorsInitializedParams& Params)
{
	if (Params.World->GetGameInstance() == GetGameInstance())
	{
		UAudioModulationStatics::ActivateBusMix(Params.World, UserBusMix);
	}
}

void UKbsAudioSubsystem::PlayUI(FGameplayTag Tag)
{
	if (UAudioComponent* Component = CreatePersistent(FindSound({UISounds.Get()}, Tag)))
	{
		Component->Play();
	}
}

void UKbsAudioSubsystem::PlayUI(const UObject* WorldContext, FGameplayTag Tag)
{
	const UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(WorldContext);
	GameInstance->GetSubsystem<UKbsAudioSubsystem>()->PlayUI(Tag);
}

void UKbsAudioSubsystem::PlayStinger(FGameplayTag Tag)
{
	UAudioComponent* Component = CreatePersistent(FindSound({UISounds.Get()}, Tag));
	if (!Component)
	{
		return;
	}
	StopStinger();
	Stinger = Component;
	Stinger->OnAudioFinishedNative.AddUObject(this, &UKbsAudioSubsystem::HandleStingerFinished);
	UAudioModulationStatics::ActivateBusMix(GetGameInstance()->GetWorld(), StingerDuckMix);
	Stinger->Play();
}

void UKbsAudioSubsystem::StopStinger()
{
	if (Stinger)
	{
		// The replaced stinger must not lift the duck of the new one.
		Stinger->OnAudioFinishedNative.RemoveAll(this);
		Stinger->Stop();
		Stinger = nullptr;
	}
}

void UKbsAudioSubsystem::HandleStingerFinished(UAudioComponent* Component)
{
	Stinger = nullptr;
	UAudioModulationStatics::DeactivateBusMix(GetGameInstance()->GetWorld(), StingerDuckMix);
}

void UKbsAudioSubsystem::SetScene(UAudioSceneDefinition* Scene)
{
	if (Scene == CurrentScene)
	{
		return;
	}

	const float FadeSeconds = Scene ? Scene->FadeSeconds : CurrentScene->FadeSeconds;
	const bool bKeepMusic = Scene && CurrentScene && Scene->Music == CurrentScene->Music && IsValid(Music.Get());
	const bool bKeepAmbience = Scene && CurrentScene && Scene->Ambience == CurrentScene->Ambience && IsValid(Ambience.Get());
	if (!bKeepMusic && IsValid(Music.Get()))
	{
		Music->FadeOut(FadeSeconds, 0.f);
	}
	if (!bKeepAmbience && IsValid(Ambience.Get()))
	{
		Ambience->FadeOut(FadeSeconds, 0.f);
	}

	CurrentScene = Scene;
	if (!bKeepMusic)
	{
		Music = Scene ? FadeInPersistent(Scene->Music, FadeSeconds) : nullptr;
	}
	if (!bKeepAmbience)
	{
		Ambience = Scene ? FadeInPersistent(Scene->Ambience, FadeSeconds) : nullptr;
	}
}

USoundBase* UKbsAudioSubsystem::FindSound(TConstArrayView<const UKbsSoundSet*> Chain, FGameplayTag Tag)
{
	// Merge everything before taking pointers: adding to the cache moves its values.
	for (const UKbsSoundSet* Set : Chain)
	{
		checkf(Set, TEXT("UKbsAudioSubsystem: null sound set in a chain"));
		if (!MergedSets.Contains(Set))
		{
			MergedSets.Add(Set, KbsAudio::Merge(*Set));
		}
	}
	TArray<const FKbsSoundMap*, TInlineAllocator<4>> Maps;
	for (const UKbsSoundSet* Set : Chain)
	{
		Maps.Add(&MergedSets.FindChecked(Set));
	}

	USoundBase* Sound = KbsAudio::Resolve(Maps, Tag);
#if !UE_BUILD_SHIPPING
	if (!Sound && !LoggedMissing.Contains(Tag))
	{
		LoggedMissing.Add(Tag);
		UE_LOG(LogKbsAudio, Log, TEXT("No sound for %s"), *Tag.ToString());
	}
#endif
	return Sound;
}

UAudioComponent* UKbsAudioSubsystem::CreatePersistent(USoundBase* Sound) const
{
	if (!Sound)
	{
		return nullptr;
	}
	return UGameplayStatics::CreateSound2D(GetGameInstance()->GetWorld(), Sound, 1.f, 1.f, 0.f, nullptr,
	                                       /*bPersistAcrossLevelTransition*/ true);
}

UAudioComponent* UKbsAudioSubsystem::FadeInPersistent(USoundBase* Sound, float FadeSeconds) const
{
	UAudioComponent* Component = CreatePersistent(Sound);
	if (Component)
	{
		Component->FadeIn(FadeSeconds);
	}
	return Component;
}
