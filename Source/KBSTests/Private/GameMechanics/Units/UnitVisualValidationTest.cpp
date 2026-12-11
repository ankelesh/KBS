#include "Misc/AutomationTest.h"
#include "Misc/DataValidation.h"
#include "GameMechanics/Units/Components/Config/UnitVisualDefinition.h"
#include "GameMechanics/Units/Components/Config/UnitRigDefinition.h"

namespace
{
	FGameplayTag Tag(const TCHAR* Name) { return FGameplayTag::RequestGameplayTag(FName(Name)); }

	bool HasIssue(const FDataValidationContext& Context, EMessageSeverity::Type Severity, const TCHAR* Fragment)
	{
		return Context.GetIssues().ContainsByPredicate([&](const FDataValidationContext::FIssue& Issue)
		{
			return Issue.Severity == Severity && Issue.Message.ToString().Contains(Fragment);
		});
	}

	UUnitRigDefinition* MakeRig(FGameplayTag Cue, FGameplayTag Requires)
	{
		UUnitRigDefinition* Rig = NewObject<UUnitRigDefinition>();
		FUnitCueReaction& Reaction = Rig->CueReactions.AddDefaulted_GetRef();
		Reaction.Cue = Cue;
		Reaction.Requires.AddTag(Requires);
		return Rig;
	}

	void AddSlot(UUnitVisualDefinition* Visual, FName Id, UUnitRigDefinition* Rig)
	{
		FUnitRigSlot& Slot = Visual->Rigs.AddDefaulted_GetRef();
		Slot.RigId = Id;
		Slot.Rig = Rig;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUnitVisualDefaultTagConflictTest,
	"KBS.Units.Visuals.Validation.DefaultTagConflict",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FUnitVisualDefaultTagConflictTest::RunTest(const FString& Parameters)
{
	UUnitVisualDefinition* Visual = NewObject<UUnitVisualDefinition>();
	Visual->DefaultVisualTags.AddTag(Tag(TEXT("Visual.Held.Bow")));
	{
		FDataValidationContext Context;
		Visual->IsDataValid(Context);
		TestFalse("A single held state is fine", HasIssue(Context, EMessageSeverity::Error, TEXT("exclude each other")));
	}
	Visual->DefaultVisualTags.AddTag(Tag(TEXT("Visual.Held.Sabre")));
	{
		FDataValidationContext Context;
		Visual->IsDataValid(Context);
		TestTrue("Two states of one group are an error", HasIssue(Context, EMessageSeverity::Error, TEXT("exclude each other")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUnitVisualReactionConflictTest,
	"KBS.Units.Visuals.Validation.ReactionConflict",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FUnitVisualReactionConflictTest::RunTest(const FString& Parameters)
{
	UUnitVisualDefinition* Visual = NewObject<UUnitVisualDefinition>();
	// One rig needs the bow for the parent cue, the other the sabre for the melee cue: the melee cue merges to both
	AddSlot(Visual, TEXT("A"), MakeRig(Tag(TEXT("Animation.Attack")), Tag(TEXT("Visual.Held.Bow"))));
	AddSlot(Visual, TEXT("B"), MakeRig(Tag(TEXT("Animation.Attack.Melee")), Tag(TEXT("Visual.Held.Sabre"))));
	FDataValidationContext Context;
	Visual->IsDataValid(Context);
	TestTrue("Exclusive requirements merged across rigs are an error",
		HasIssue(Context, EMessageSeverity::Error, TEXT("exclude each other")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUnitRigUngatedCueTest,
	"KBS.Units.Visuals.Validation.UngatedCue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FUnitRigUngatedCueTest::RunTest(const FString& Parameters)
{
	{
		const UUnitRigDefinition* Rig = MakeRig(Tag(TEXT("Animation.HitReaction")), Tag(TEXT("Visual.Held.Bow")));
		FDataValidationContext Context;
		Rig->IsDataValid(Context);
		TestTrue("Reactions on ungated cues are an error", HasIssue(Context, EMessageSeverity::Error, TEXT("would be ignored")));
	}
	{
		const UUnitRigDefinition* Rig = MakeRig(Tag(TEXT("Animation.Attack")), Tag(TEXT("Visual.Held.Bow")));
		FDataValidationContext Context;
		Rig->IsDataValid(Context);
		TestFalse("Attack cues are allowed", HasIssue(Context, EMessageSeverity::Error, TEXT("would be ignored")));
	}
	return true;
}
