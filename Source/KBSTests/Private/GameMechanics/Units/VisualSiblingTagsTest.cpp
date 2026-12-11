#include "Misc/AutomationTest.h"
#include "GameplayTagsManager.h"
#include "Presentation/Tactical/Converters/VisualCueActions.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVisualSiblingTagsTest,
	"KBS.Units.Visuals.SiblingStateTags",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FVisualSiblingTagsTest::RunTest(const FString& Parameters)
{
	const FGameplayTag Bow = FGameplayTag::RequestGameplayTag(TEXT("Visual.Held.Bow"));
	const FGameplayTag Sabre = FGameplayTag::RequestGameplayTag(TEXT("Visual.Held.Sabre"));
	const FGameplayTag Spear = FGameplayTag::RequestGameplayTag(TEXT("Visual.Held.Spear"));
	const FGameplayTag WingsOpen = FGameplayTag::RequestGameplayTag(TEXT("Visual.Wings.Open"));

	const FGameplayTagContainer Siblings = TacticalLogConverters::SiblingStateTags(Bow);
	TestTrue("Other held weapons exclude the bow", Siblings.HasTagExact(Sabre) && Siblings.HasTagExact(Spear));
	TestFalse("A state is not its own sibling", Siblings.HasTagExact(Bow));
	TestFalse("Other groups are untouched", Siblings.HasTagExact(WingsOpen));
	return true;
}
