#pragma once
#include "CoreMinimal.h"
#include "KbsAudioChannel.generated.h"

// One Control Bus and one player volume each. Stored by name in GameUserSettings.ini.
UENUM(BlueprintType)
enum class EKbsAudioChannel : uint8
{
	Master,
	Music,
	Ambience,
	Combat,
	Foley,
	Voice,
	UI,
	Count UMETA(Hidden)
};
