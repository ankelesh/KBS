#pragma once
#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Containers/ArrayView.h"
#include "UnitCueReaction.generated.h"

class UUnitRigDefinition;

USTRUCT(BlueprintType)
struct FVisualStateChange
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual State")
	FGameplayTagContainer Add;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual State")
	FGameplayTagContainer Remove;
};

// What the visual state must look like before a cue (an attack, a reload...) is presented, and what it becomes
// at the release frame. Gameplay only emits the cue; this data decides the rest.
USTRUCT(BlueprintType)
struct FUnitCueReaction
{
	GENERATED_BODY()
	// Matched with parent-tag fallback (Animation.Attack.Melee.Slash -> Animation.Attack.Melee)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue")
	FGameplayTag Cue;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue")
	FGameplayTagContainer Requires;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Cue")
	FVisualStateChange Result;
};

namespace UnitCue
{
	// A rig reacts with its most specific reaction at or above Cue (parent-tag fallback); the rigs' results are
	// merged by union. Shared by runtime (UUnitVisualsComponent::ResolveCue) and validation so both apply the same rule.
	KBS_API FUnitCueReaction Merge(TConstArrayView<const UUnitRigDefinition*> RigDefs, FGameplayTag Cue);
}
