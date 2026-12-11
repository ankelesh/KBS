#include "Presentation/Tactical/Converters/VisualCueActions.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Components/UnitVisualsComponent.h"
#include "GameplayTagsManager.h"
#include "Presentation/Tactical/Actions/TacticalMontagePresentationAction.h"

FGameplayTagContainer TacticalLogConverters::SiblingStateTags(FGameplayTag State)
{
	const FGameplayTag Parent = State.RequestDirectParent();
	// The group root (Visual.Held) must itself sit under Visual, or "siblings" would be every visual state
	checkf(Parent.IsValid() && Parent.RequestDirectParent().IsValid(),
		TEXT("Visual state tag '%s' must be nested as Visual.<Group>.<State>"), *State.ToString());
	FGameplayTagContainer Siblings = UGameplayTagsManager::Get().RequestGameplayTagChildren(Parent);
	Siblings.RemoveTag(State);
	return Siblings;
}

void TacticalLogConverters::AppendVisualCueActions(AUnit* Unit, FGameplayTag Cue, FName ExitNotifyName,
                                                   TArray<TObjectPtr<UPresentationSequenceAction>>& OutActions)
{
	const FUnitCueReaction Reaction = Unit->GetVisualsComponent()->ResolveCue(Cue);

	for (const FGameplayTag& Required : Reaction.Requires)
	{
		UTacticalMontagePresentationAction* Transition = NewObject<UTacticalMontagePresentationAction>();
		// Transition montages are optional: without one the state still flips, just without a draw animation
		Transition->Context.Actor = Unit;
		Transition->Context.MontageTag = Unit->GetVisualsComponent()->ResolveTransition(Required);
		Transition->Gate.SkipIfAllActive.AddTag(Required);
		Transition->Gate.OnExit.Add.AddTag(Required);
		Transition->Gate.OnExit.Remove = SiblingStateTags(Required);
		OutActions.Add(Transition);
	}

	if (!Unit->GetVisualsComponent()->HasMontage(Cue) && Reaction.Result.Add.IsEmpty() && Reaction.Result.Remove.IsEmpty())
	{
		return;
	}
	UTacticalMontagePresentationAction* Swing = NewObject<UTacticalMontagePresentationAction>();
	Swing->Context.Actor = Unit;
	Swing->Context.MontageTag = Cue;
	Swing->Context.EarlyExitNotifyName = ExitNotifyName;
	Swing->Gate.OnExit = Reaction.Result;
	OutActions.Add(Swing);
}
