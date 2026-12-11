#pragma once
#include "CoreMinimal.h"
#include "GameMechanics/Units/Components/Config/UnitCueReaction.h"
#include "Presentation/Core/Actions/MontagePresentationAction.h"
#include "TacticalMontagePresentationAction.generated.h"

// Evaluated at execution time (build-time state is stale inside a flat sequence)
USTRUCT(BlueprintType)
struct FVisualStateGate
{
	GENERATED_BODY()

	// Action finishes immediately, without playing, when the unit already has all of these tags
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual State")
	FGameplayTagContainer SkipIfAllActive;

	// Applied to the unit's visual state when the montage exits (the early-exit notify for swings)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual State")
	FVisualStateChange OnExit;
};

// Tactical-aware montage action: gates on and updates the unit's presentation-only visual state tags.
// Without a montage it only applies the state change.
UCLASS(BlueprintType, Blueprintable)
class KBS_API UTacticalMontagePresentationAction : public UMontagePresentationAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual State")
	FVisualStateGate Gate;

protected:
	virtual void OnExecute(EPlaybackMode PlaybackMode) override;
	virtual void OnMontageExit(EVisualActionResult ExitResult) override;

private:
	class AUnit& GetUnit() const;
	void ApplyExitState() const;
};
