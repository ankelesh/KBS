#pragma once
#include "CoreMinimal.h"


UENUM(BlueprintType)
enum class ETeamSide : uint8
{
	Attacker UMETA(DisplayName = "Attacker"),
	Defender UMETA(DisplayName = "Defender")
};

inline FText GetTeamSideDisplayName(ETeamSide Side)
{
	return Side == ETeamSide::Attacker
		? NSLOCTEXT("TeamSide", "Attacker", "Attacker")
		: NSLOCTEXT("TeamSide", "Defender", "Defender");
}
