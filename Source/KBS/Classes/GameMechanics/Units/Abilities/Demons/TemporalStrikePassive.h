#pragma once
#include "CoreMinimal.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"
#include "TemporalStrikePassive.generated.h"

/**
 * Passive: a damaging hit on a target that already has timed effects prolongs all of them, heals the owner
 * per prolonged effect and replaces the weapon's own effects. No roll; other hits are left alone.
 */
UCLASS()
class KBS_API UTemporalStrikePassive : public UUnitAbility
{
	GENERATED_BODY()
public:
	virtual void Subscribe() override;
	virtual void Unsubscribe() override;
	virtual bool CanExecute() const override { return false; }

private:
	// Runs before the weapon's effects are applied
	void OnEffectApplication(FCombatContext& Context, FHitInstance& Hit);
};
