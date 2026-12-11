#pragma once
#include "CoreMinimal.h"
#include "GameplayTypes/CombatTypes.h"

class AUnit;
class UWeapon;
class UBattleEffect;
enum class ETargetReach : uint8;

/**
 * Pure stateless damage calculation utilities.
 * All methods are static - no subsystem overhead.
 */
class KBS_API FDamageCalculation
{
public:
	// Damage calculations
	static float CalculateHitChance(AUnit* Attacker, UCombatDescriptor* Descriptor, AUnit* Target);
	static FDamageResult CalculateDamage(AUnit* Attacker, UCombatDescriptor* Descriptor, AUnit* Target);
	static FDamageResult CalculateDamageNoAttacker(UCombatDescriptor* Descriptor, AUnit* Target);
	static float CalculateEffectApplication(AUnit* Attacker, UBattleEffect* Effect, AUnit* Target);
	static FDamageResult CalculateHeal(AUnit* Attacker, UCombatDescriptor* Descriptor, AUnit* Target);

	// Descriptor selection
	// Excluded: a weapon the caller has already used and wants skipped (see Combined Warfare).
	static UCombatDescriptor* SelectMaxReachDescriptor(AUnit* Unit, bool bAutoAttackOnly = false, const UWeapon* Excluded = nullptr);
	static UCombatDescriptor* SelectSpellDescriptor(AUnit* Unit);
	static UWeapon* SelectWeaponForTarget(AUnit* Attacker, AUnit* Target, bool bAutoAttackOnly = false, const UWeapon* Excluded = nullptr);

	// Spell scaling: sets embedded descriptor's base damage from spell descriptor's modified damage
	static void ApplySpellScaling(UCombatDescriptor* EmbeddedDescriptor, UCombatDescriptor* SpellDescriptor, float Multiplier, int32 FlatBonus);

	// Combat resolution
	static FPreviewHitResult PreviewDamage(AUnit* Attacker, UCombatDescriptor* Descriptor, AUnit* Target);

	static bool PerformAccuracyRoll(float HitChance, float& OutRoll);
	static bool IsFriendlyReach(ETargetReach Reach);
	// Melee (ClosestEnemies) never reaches from or into a flank-delayed unit
	static bool IsMeleeBlockedByFlank(ETargetReach Reach, const AUnit* Attacker, const AUnit* Target);
	static EDamageSource SelectBestDamageSource(const TSet<EDamageSource>& DamageSources, AUnit* Target);

private:
	static FDamageResult CalculateDamageInternal(UCombatDescriptor* Descriptor, AUnit* Target, bool bOnFlank);
};
