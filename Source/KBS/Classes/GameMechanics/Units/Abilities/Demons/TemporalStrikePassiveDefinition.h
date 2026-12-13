#pragma once
#include "CoreMinimal.h"
#include "GameMechanics/Units/Abilities/UnitAbilityDefinition.h"
#include "TemporalStrikePassiveDefinition.generated.h"

UCLASS(BlueprintType)
class KBS_API UTemporalStrikePassiveDefinition : public UUnitAbilityDefinition
{
	GENERATED_BODY()
public:
	UTemporalStrikePassiveDefinition();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Temporal Strike", meta = (ClampMin = "1"))
	int32 ProlongTurns = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Temporal Strike", meta = (ClampMin = "0"))
	int32 HealPerEffect = 20;
};
