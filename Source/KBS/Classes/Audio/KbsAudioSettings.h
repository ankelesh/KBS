#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "KbsAudioSettings.generated.h"

class UKbsSoundSet;
class USoundControlBus;
class USoundControlBusMix;

UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "KBS Audio"))
class KBS_API UKbsAudioSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// UI sounds and stingers.
	UPROPERTY(Config, EditAnywhere, Category = "Sets")
	TSoftObjectPtr<UKbsSoundSet> UISounds;

	// Last link of every unit's lookup chain.
	UPROPERTY(Config, EditAnywhere, Category = "Sets")
	TSoftObjectPtr<UKbsSoundSet> DefaultUnitSounds;

	UPROPERTY(Config, EditAnywhere, Category = "Buses")
	TSoftObjectPtr<USoundControlBus> MasterBus;

	UPROPERTY(Config, EditAnywhere, Category = "Buses")
	TSoftObjectPtr<USoundControlBus> MusicBus;

	UPROPERTY(Config, EditAnywhere, Category = "Buses")
	TSoftObjectPtr<USoundControlBus> AmbienceBus;

	UPROPERTY(Config, EditAnywhere, Category = "Buses")
	TSoftObjectPtr<USoundControlBus> CombatBus;

	UPROPERTY(Config, EditAnywhere, Category = "Buses")
	TSoftObjectPtr<USoundControlBus> FoleyBus;

	UPROPERTY(Config, EditAnywhere, Category = "Buses")
	TSoftObjectPtr<USoundControlBus> VoiceBus;

	UPROPERTY(Config, EditAnywhere, Category = "Buses")
	TSoftObjectPtr<USoundControlBus> UIBus;

	UPROPERTY(Config, EditAnywhere, Category = "Mixes")
	TSoftObjectPtr<USoundControlBusMix> UserBusMix;

	// Active while a stinger plays.
	UPROPERTY(Config, EditAnywhere, Category = "Mixes")
	TSoftObjectPtr<USoundControlBusMix> StingerDuckMix;
};
