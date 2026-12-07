#pragma once

#include "CoreMinimal.h"
#include "UI/Common/Widgets/EffectBadgeSetup.h"

class UBattleEffect;

// Single source of effect badges (effect lists, medallion sockets)
namespace EffectBadge
{
	KBS_API FEffectBadgeSetup FromEffect(const UBattleEffect* Effect);
}
