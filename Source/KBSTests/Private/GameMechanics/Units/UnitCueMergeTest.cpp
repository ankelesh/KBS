#include "Misc/AutomationTest.h"
#include "GameMechanics/Units/Components/Config/UnitCueReaction.h"
#include "GameMechanics/Units/Components/Config/UnitRigDefinition.h"
#include "GameplayTagsManager.h"

namespace
{
	// Native tags are not exported from the game module, so the test requests them by name
	FGameplayTag Tag(const TCHAR* Name) { return FGameplayTag::RequestGameplayTag(FName(Name)); }

	UUnitRigDefinition* MakeRig(FGameplayTag Cue, FGameplayTag Requires)
	{
		UUnitRigDefinition* Rig = NewObject<UUnitRigDefinition>();
		FUnitCueReaction& Reaction = Rig->CueReactions.AddDefaulted_GetRef();
		Reaction.Cue = Cue;
		Reaction.Requires.AddTag(Requires);
		return Rig;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUnitCueMergeTest,
	"KBS.Units.Visuals.CueMerge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FUnitCueMergeTest::RunTest(const FString& Parameters)
{
	const UUnitRigDefinition* BowRig = MakeRig(Tag(TEXT("Animation.Attack")), Tag(TEXT("Visual.Held.Bow")));
	const UUnitRigDefinition* SabreRig = MakeRig(Tag(TEXT("Animation.Attack.Melee")), Tag(TEXT("Visual.Held.Sabre")));

	const FUnitCueReaction Ranged = UnitCue::Merge({BowRig, SabreRig}, Tag(TEXT("Animation.Attack")));
	TestTrue("Exact parent cue requires the bow", Ranged.Requires.HasTagExact(Tag(TEXT("Visual.Held.Bow"))));
	TestFalse("A deeper reaction does not apply to its parent cue", Ranged.Requires.HasTagExact(Tag(TEXT("Visual.Held.Sabre"))));

	// Each rig resolves on its own: BowRig falls back to its parent-tag reaction, SabreRig matches exactly; results are unioned
	const FUnitCueReaction Melee = UnitCue::Merge({BowRig, SabreRig}, Tag(TEXT("Animation.Attack.Melee")));
	TestTrue("Parent fallback applies to the rig without an exact reaction", Melee.Requires.HasTagExact(Tag(TEXT("Visual.Held.Bow"))));
	TestTrue("Exact reaction applies", Melee.Requires.HasTagExact(Tag(TEXT("Visual.Held.Sabre"))));

	const FUnitCueReaction Unrelated = UnitCue::Merge({BowRig, SabreRig}, Tag(TEXT("Animation.Death")));
	TestTrue("A cue no rig reacts to merges to nothing", Unrelated.Requires.IsEmpty() && Unrelated.Result.Add.IsEmpty());
	return true;
}
