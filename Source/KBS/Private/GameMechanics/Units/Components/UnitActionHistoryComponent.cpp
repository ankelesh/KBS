#include "GameMechanics/Units/Components/UnitActionHistoryComponent.h"
#include "GameMechanics/Units/Components/Config/UnitActionHistoryCmpConfig.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"
#include "GameMechanics/Units/Unit.h"

void UUnitActionHistoryComponent::BeginPlay()
{
	Super::BeginPlay();
	AUnit* OwnerUnit = Cast<AUnit>(GetOwner());
	checkf(OwnerUnit, TEXT("UUnitActionHistoryComponent must be attached to AUnit"));
	OwnerUnit->OnUnitAbilityUsed.AddDynamic(this, &UUnitActionHistoryComponent::OnAbilityUsed);
}

void UUnitActionHistoryComponent::InitializeFromConfig(const FUnitActionHistoryCmpConfig& Config)
{
	for (const FGameplayTag& Step : Config.TargetSequence)
	{
		checkf(Config.TrackedActions.Contains(Step), TEXT("Action history: sequence step '%s' is not a tracked action"),
		       *Step.ToString());
	}
	checkf(Config.SequenceReward.Icon || Config.TargetSequence.IsEmpty(), TEXT("Action history: sequence reward has no icon"));
	TrackedActions = Config.TrackedActions;
	ActionDescriptions = Config.ActionDescriptions;
	SequenceReward = Config.SequenceReward;
	Tracker.Init(Config.TargetSequence);
}

void UUnitActionHistoryComponent::ResetSequence()
{
	Tracker.ResetSequence();
	OnHistoryChanged.Broadcast();
}

const FText& UUnitActionHistoryComponent::GetActionDescription(const FGameplayTag& Action) const
{
	const FText* Description = ActionDescriptions.Find(Action);
	return Description ? *Description : FText::GetEmpty();
}

void UUnitActionHistoryComponent::OnAbilityUsed(AUnit* Unit, UUnitAbility* Ability)
{
	if (Unit->IsDead())
		return;

	const FGameplayTagContainer AbilityTags = Ability->GetTags();
	const FGameplayTag* Action = TrackedActions.FindByPredicate([&AbilityTags](const FGameplayTag& Tracked)
	{
		return AbilityTags.HasTag(Tracked);
	});
	if (!Action)
		return;

	const FActionSequenceTracker::FResult Result = Tracker.Record(*Action);
	OnActionRecorded.Broadcast(*Action, Result.bChangedFromPrevious);
	if (Result.bCompleted)
		OnSequenceCompleted.Broadcast();
	OnHistoryChanged.Broadcast();
}
