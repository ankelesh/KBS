#include "GameMechanics/Units/Stats/UnitStatusContainer.h"
#include "MovementBoardFixture.h"
#include "GameplayTypes/FlankRules.h"
#include "Misc/AutomationTest.h"

namespace KbsFlankPriceTest
{
    // Above both air discounts and distinct in every sum, so a case shows which parts were charged
    constexpr int32 Ordinary = 7;
    constexpr int32 Extra = 5;

    constexpr ETacGridLayer Ground = ETacGridLayer::Ground;
    constexpr ETacGridLayer Air = ETacGridLayer::Air;

    struct FPriceCase
    {
        const TCHAR* Name;
        FTacCoordinates From;
        FTacCoordinates To;
        int32 Expected;
        EMovementPattern Pattern = EMovementPattern::Orthogonal;
        int32 CaseOrdinary = Ordinary;
        int32 CaseExtra = Extra;
    };

    // Entrance rows are 1 and 3, rear rows 0 and 4, flank columns 0 and 4
    static const FPriceCase PriceCases[] =
    {
        { TEXT("Neighbour_ToEntrance"),        {3, 1}, {3, 0}, 0 },
        { TEXT("OtherRow_ToEntrance"),         {2, 1}, {3, 0}, 7 },
        { TEXT("Neighbour_ToRear"),            {4, 1}, {4, 0}, 0 },
        { TEXT("OtherRow_ToRear"),             {3, 1}, {4, 0}, 12 },
        { TEXT("TopRightSide_ToRear"),         {2, 3}, {0, 4}, 12 },
        { TEXT("Entrance_ToRear"),             {3, 0}, {4, 0}, 5 },
        { TEXT("Rear_ToEntrance"),             {4, 0}, {3, 0}, 0 },
        { TEXT("Air_ToEntrance"),              {3, 1, Air}, {3, 0}, 4 },
        { TEXT("Air_ToRear"),                  {3, 1, Air}, {4, 0}, 3 },
        { TEXT("Air_AnyToAny_ToEntrance"),     {0, 2, Air}, {3, 0}, 4, EMovementPattern::AnyToAny },
        { TEXT("Air_ToEntrance_Clamped"),      {3, 1, Air}, {3, 0}, 0, EMovementPattern::Orthogonal, 2, 1 },
        { TEXT("Air_ToRear_Clamped"),          {3, 1, Air}, {4, 0}, 0, EMovementPattern::Orthogonal, 2, 1 },
        { TEXT("Ground_AnyToAny"),             {0, 2}, {4, 0}, 0, EMovementPattern::AnyToAny },
        { TEXT("EndsInAir"),                   {2, 1, Air}, {3, 0, Air}, 0 },
        { TEXT("TakeOffIntoFlankColumn"),      {2, 1}, {3, 0, Air}, 0 },
        { TEXT("LeavingFlank"),                {3, 0}, {3, 1}, 0 },
    };
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FFlankPriceTest,
    "KBS.Grid.Flank.EntryPrice",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

void FFlankPriceTest::GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const
{
    for (const auto& Case : KbsFlankPriceTest::PriceCases)
    {
        OutBeautifiedNames.Add(Case.Name);
        OutTestCommands.Add(Case.Name);
    }
}

bool FFlankPriceTest::RunTest(const FString& Parameters)
{
    using namespace KbsFlankPriceTest;
    const FPriceCase* Case = Algo::FindByPredicate(PriceCases,
        [&](const FPriceCase& Candidate) { return Parameters == Candidate.Name; });
    if (!TestNotNull(TEXT("Known case"), Case))
        return false;

    TestEqual(TEXT("Entry price"),
        FFlankRules::EntryPrice(Case->From, Case->To, Case->Pattern, Case->CaseOrdinary, Case->CaseExtra),
        Case->Expected);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFlankDelayWaitTest, "KBS.Grid.Flank.DelayWait",
                                 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFlankDelayWaitTest::RunTest(const FString& Parameters)
{
	using namespace KbsMovementTest;
	const FBoardFixture Fixture({ .Ground = {{
		{ {},  {},  {},  {},  {} },
		{ {},  {},  {},  {},  {} },
		{ {},  {},  {},  {},  {} },
		{ M,   {},  {},  {},  {} },
		{ {},  {},  {},  {},  {} },
	}} });
	AUnit& Unit = Fixture.GetMover();
	Unit.GetStats().Status.SetFlankDelay(2);

	Unit.HandleTurnEnd(false);
	TestEqual(TEXT("Waiting keeps the delay"), Unit.GetStats().Status.FlankTurnsLeft(), 2);
	Unit.HandleTurnEnd();
	TestEqual(TEXT("A spent turn ticks it"), Unit.GetStats().Status.FlankTurnsLeft(), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FFlankDelayCounterTest,
    "KBS.Grid.Flank.DelayCounter",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FFlankDelayCounterTest::RunTest(const FString& Parameters)
{
    FUnitStatusContainer Status;
    Status.AddFlankDelay(1);
    Status.TickFlankDelay();
    TestEqual(TEXT("The turn the delay is paid in does not count"), Status.FlankTurnsLeft(), 1);
    Status.TickFlankDelay();
    TestEqual(TEXT("The skipped turn does"), Status.FlankTurnsLeft(), 0);

    const FGuid Paralyze = FGuid::NewGuid();
    Status.SetFlankDelay(1);
    Status.BlockTurn(Paralyze);
    Status.TickFlankDelay();
    TestEqual(TEXT("A blocked turn does not count"), Status.FlankTurnsLeft(), 1);
    Status.RemoveStatus(EUnitStatus::TurnBlocked, Paralyze);
    const FGuid Pin = FGuid::NewGuid();
    Status.Pin(Pin);
    Status.TickFlankDelay();
    TestEqual(TEXT("A pinned turn does not count"), Status.FlankTurnsLeft(), 1);
    Status.RemoveStatus(EUnitStatus::Pinned, Pin);
    Status.TickFlankDelay();
    TestEqual(TEXT("The next free turn does"), Status.FlankTurnsLeft(), 0);
    return true;
}
