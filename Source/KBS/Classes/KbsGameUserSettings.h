#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "KbsGameUserSettings.generated.h"

// Per-user settings, stored in GameUserSettings.ini. Named in DefaultEngine.ini.
UCLASS()
class KBS_API UKbsGameUserSettings : public UGameUserSettings
{
	GENERATED_BODY()
public:
	int32 GetSettingsVersion() const { return SettingsVersion; }

private:
	// Raise when a stored value changes meaning, so old files can be migrated
	UPROPERTY(Config)
	int32 SettingsVersion = 1;
};
