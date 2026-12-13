#include "Misc/AutomationTest.h"
#include "Audio/KbsSoundSet.h"
#include "GameplayTagsManager.h"
#include "Sound/SoundWave.h"

namespace
{
	FGameplayTag AudioTag(const TCHAR* Suffix)
	{
		return FGameplayTag::RequestGameplayTag(*FString::Printf(TEXT("Audio.%s"), Suffix));
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKbsSoundSetMergeTest,
	"KBS.Audio.SoundSet.Merge",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FKbsSoundSetMergeTest::RunTest(const FString& Parameters)
{
	USoundBase* Own = NewObject<USoundWave>();
	USoundBase* First = NewObject<USoundWave>();
	USoundBase* Second = NewObject<USoundWave>();
	UKbsSoundSegment* FirstSegment = NewObject<UKbsSoundSegment>();
	FirstSegment->Sounds = {{AudioTag(TEXT("Unit.Reaction.Hit")), First}, {AudioTag(TEXT("Unit.Reaction.Death")), First}};
	UKbsSoundSegment* SecondSegment = NewObject<UKbsSoundSegment>();
	SecondSegment->Sounds = {{AudioTag(TEXT("Unit.Reaction.Death")), Second}, {AudioTag(TEXT("Unit.Step")), Second}};
	UKbsSoundSet* Set = NewObject<UKbsSoundSet>();
	Set->Sounds = {{AudioTag(TEXT("Unit.Reaction.Hit")), Own}, {AudioTag(TEXT("Unit.Step")), nullptr}};
	Set->Segments = {FirstSegment, SecondSegment};

	const FKbsSoundMap Merged = KbsAudio::Merge(*Set);

	TestTrue("Own beats segments", Merged.Sounds.FindRef(AudioTag(TEXT("Unit.Reaction.Hit"))) == Own);
	TestTrue("Earlier segment beats later", Merged.Sounds.FindRef(AudioTag(TEXT("Unit.Reaction.Death"))) == First);
	TestTrue("An empty entry hides nothing", Merged.Sounds.FindRef(AudioTag(TEXT("Unit.Step"))) == Second);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FKbsSoundSetResolveTest,
	"KBS.Audio.SoundSet.Resolve",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FKbsSoundSetResolveTest::RunTest(const FString& Parameters)
{
	USoundBase* Parent = NewObject<USoundWave>();
	USoundBase* Exact = NewObject<USoundWave>();
	FKbsSoundMap Near;
	Near.Sounds = {{AudioTag(TEXT("Unit.Attack")), Parent}};
	FKbsSoundMap Far;
	Far.Sounds = {{AudioTag(TEXT("Unit.Attack.Melee.Swing")), Exact}};
	const TArray<const FKbsSoundMap*> Chain = {&Near, &Far};

	TestTrue("Exact in a later map beats a parent in an earlier one",
	         KbsAudio::Resolve(Chain, AudioTag(TEXT("Unit.Attack.Melee.Swing"))) == Exact);
	TestTrue("Falls back element by element", KbsAudio::Resolve(Chain, AudioTag(TEXT("Unit.Attack.Melee.Hit"))) == Parent);
	TestTrue("Unknown tag is silence", KbsAudio::Resolve(Chain, AudioTag(TEXT("Unit.Reaction.Hit"))) == nullptr);
	TestTrue("Empty chain is silence", KbsAudio::Resolve({}, AudioTag(TEXT("Unit.Attack"))) == nullptr);
	return true;
}
