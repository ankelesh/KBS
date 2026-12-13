#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Misc/DataValidation.h"
#include "GameMechanics/Units/Components/Config/UnitVisualDefinition.h"
#include "GameMechanics/Units/Components/Config/UnitCueReaction.h"
#include "UnitRigDefinition.generated.h"

class UUnitAnimInstance;
class UKbsSoundSet;

// One animated rig: meshes posed by one primary skeletal mesh and its AnimBP. Reusable across units
// (e.g. the same horse rig under different riders); placed into a unit by FUnitRigSlot.
UCLASS(BlueprintType)
class KBS_API UUnitRigDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	// Rig-specific sounds override matching entries on the unit visual definition.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UKbsSoundSet> Sounds;

	// Exactly one skeletal mesh is primary: it runs the AnimBP, the others follow its pose.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	TArray<FUnitMeshDescriptor> Meshes;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TSubclassOf<UUnitAnimInstance> AnimationClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UUnitAnimationSet> AnimationSet;

	// Merged with the other rigs' reactions by UnitCue::Merge
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual State")
	TArray<FUnitCueReaction> CueReactions;

	// Visual state a cue switches to -> tag of the montage in AnimationSet played for the switch (e.g. drawing the
	// sabre). Optional per state: without an entry the state flips with no transition animation.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual State")
	TMap<FGameplayTag, FGameplayTag> StateTransitions;

	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
};
