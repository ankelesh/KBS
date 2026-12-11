#pragma once
#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

// Common animation tags used by UUnitVisualsComponent for standard unit reactions.
// AnimationSet montage map is keyed by these tags (or their subtags).
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ANIM_ATTACK)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ANIM_HIT_REACTION)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ANIM_DEATH)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ANIM_FLOURISH)

UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_ANIM_ATTACK_MELEE)

// Unit-wide presentation state held by UUnitVisualsComponent (never read by gameplay).
// Convention: Visual.<Group>.<State>. All states of one group are mutually exclusive: switching to one removes its
// siblings (see AppendVisualCueActions). State that can combine with another must live under a different root.
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_VISUAL_HELD_BOW)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_VISUAL_HELD_SABRE)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_VISUAL_HELD_SPEAR)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_VISUAL_WINGS_OPEN)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_VISUAL_WINGS_FOLDED)

// Transition montage keys in the animation set.
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_VISUAL_TRANSITION_EQUIP_BOW)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_VISUAL_TRANSITION_EQUIP_SABRE)
