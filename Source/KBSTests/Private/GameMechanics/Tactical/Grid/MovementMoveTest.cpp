#include "MovementBoardFixture.h"
#include "GameplayTypes/CombatConstants.h"

namespace KbsMovementTest
{
    struct FMoveCase
    {
        const TCHAR* Name;
        EMovementPattern Pattern;
        EMovementLayer MovementLayer = EMovementLayer::Ground;
        FBoards Before; // the commanded cell is marked To / ToA
        FBoards After;
        int32 ExpectedFlankDelay = 0; // turns
        int32 InitialFlankDelay = 0;
    };

    static const FMoveCase MoveCases[] =
    {
        {
            .Name = TEXT("Step"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  To,  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("Swap_TradesPlaces"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  ToA, {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  A,   {},  {} },
                { {},  {},  M,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("Flank_Neighbour_ToEntrance_Free"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { To,  M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("Flank_Linear_OtherRow_Delayed"),
            .Pattern = EMovementPattern::Linear,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  M,   {} },
                { {},  {},  {},  {},  To },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  M  },
                { {},  {},  {},  {},  {} },
            }} },
            .ExpectedFlankDelay = EntranceDelay,
        },
        {
            .Name = TEXT("Flank_EntranceToRear_Delayed"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
                { To,  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
            }} },
            .ExpectedFlankDelay = RearDelay,
        },
        {
            .Name = TEXT("Flank_RearToEntrance_KeepsDelay"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { To,  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .ExpectedFlankDelay = 2,
            .InitialFlankDelay = 2,
        },
        {
            .Name = TEXT("Flank_AnyToAny_NotDelayed"),
            .Pattern = EMovementPattern::AnyToAny,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  {},  {},  {} },
                { To,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("Flank_AnyToAny_SwapPushesAllyIn"),
            .Pattern = EMovementPattern::AnyToAny,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  ToA, {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { A,   {},  M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("Flank_Leaving_NotDelayed"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   To,  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_Step"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M2,  {},  {} },
                { {},  {},  M2,  {},  {} },
                { {},  {},  To,  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M2,  {},  {} },
                { {},  {},  M2,  {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_LateralStep_ClickedBesideExtraCell"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  To,  M2,  {},  {} },
                { {},  {},  M2,  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M2,  {},  {},  {} },
                { {},  M2,  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_CollapsesIntoFlank"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M2,  {},  {},  {} },
                { To,  M2,  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M2,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_UnfoldsLeavingFlank"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M2,  To,  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M2,  {},  {},  {} },
                { {},  M2,  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("CrossLayer_TakeOff"),
            .Pattern = EMovementPattern::Orthogonal,
            .MovementLayer = EMovementLayer::CrossLayer,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }}, .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  To,  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("CrossLayer_LandingInFlank_Discounted"),
            .Pattern = EMovementPattern::Orthogonal,
            .MovementLayer = EMovementLayer::CrossLayer,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { To,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }}, .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .ExpectedFlankDelay = EntranceDelay - AIR_ENTRY_ORDINARY_DISCOUNT,
        },
        {
            .Name = TEXT("CrossLayer_TakeOffIntoFlank_NotDelayed"),
            .Pattern = EMovementPattern::Orthogonal,
            .MovementLayer = EMovementLayer::CrossLayer,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }}, .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { To,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("Flank_OtherRow_ToRear_Delayed"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M,   {},  {},  {} },
                { To,  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
            }} },
            .ExpectedFlankDelay = EntranceDelay + RearDelay,
        },
        {
            .Name = TEXT("Flank_EntranceFromFarEndOfSideColumn_Delayed"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { To,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .ExpectedFlankDelay = EntranceDelay,
        },
        {
            .Name = TEXT("Air_FlankColumn_NotDelayed"),
            .Pattern = EMovementPattern::Orthogonal,
            .MovementLayer = EMovementLayer::Air,
            .Before = { .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { To,  M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("CrossLayer_LandingInRear_Discounted"),
            .Pattern = EMovementPattern::Orthogonal,
            .MovementLayer = EMovementLayer::CrossLayer,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { To,  {},  {},  {},  {} },
            }}, .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M,   {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
            }} },
            .ExpectedFlankDelay = RearDelay - AIR_ENTRY_EXTRA_DISCOUNT,
        },
        {
            .Name = TEXT("Flank_Neighbour_ToRear_Free"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { To,  M,   {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("Flank_EntranceToRear_AddsToRemaining"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
                { To,  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
            }} },
            .ExpectedFlankDelay = 1 + RearDelay,
            .InitialFlankDelay = 1,
        },
        {
            .Name = TEXT("TwoCell_ExtraCellBesideEntrance_Free"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { To,  M2,  {},  {},  {} },
                { {},  M2,  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M2,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_OtherRow_ToEntrance_Delayed"),
            .Pattern = EMovementPattern::Orthogonal,
            .Before = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  M2,  {},  {},  {} },
                { {},  M2,  {},  {},  {} },
                { To,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .After = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M2,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .ExpectedFlankDelay = EntranceDelay,
        },
    };
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FMovementMoveTest,
    "KBS.Grid.Movement.Move",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

void FMovementMoveTest::GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const
{
    for (const auto& Case : KbsMovementTest::MoveCases)
    {
        OutBeautifiedNames.Add(Case.Name);
        OutTestCommands.Add(Case.Name);
    }
}

bool FMovementMoveTest::RunTest(const FString& Parameters)
{
    using namespace KbsMovementTest;
    const FMoveCase* Case = Algo::FindByPredicate(MoveCases,
        [&](const FMoveCase& Candidate) { return Parameters == Candidate.Name; });
    if (!TestNotNull(TEXT("Known case"), Case))
        return false;

    TOptional<FTacCoordinates> Command;
    ForEachCell([&](const FTacCoordinates& Cell)
    {
        if (At(Case->Before, Cell) == To || At(Case->Before, Cell) == ToA)
            Command = Cell;
    });
    if (!TestTrue(TEXT("Case marks a commanded cell"), Command.IsSet()))
        return false;

    const FBoardFixture Fixture(Case->Before);
    AUnit& Mover = Fixture.GetMover();
    Mover.GetStats().Status.SetFlankDelay(Case->InitialFlankDelay);

    FTargetingDescriptor Targeting;
    Targeting.Strategy = ETargetingStrategy::Movement;
    Targeting.MovementPattern = Case->Pattern;
    Targeting.MovementLayer = Case->MovementLayer;
    TestTrue(TEXT("Commanded cell is offered by targeting"),
        Fixture.GetTargeting().HasValidTargetAtCell(&Mover, *Command, Targeting));

    if (!TestTrue(TEXT("Move succeeds"), Fixture.GetMovement().MoveUnit(&Mover, *Command, Case->Pattern)))
        return false;

    const FBoards Actual = Fixture.Snapshot();
    if (!SameBoards(Actual, Case->After))
        AddError(FString::Printf(TEXT("Before:%s\nExpected:%s\nActual:%s"),
            *ToText(Case->Before), *ToText(Case->After), *ToText(Actual)));

    TestEqual(TEXT("Mover flank delay"), Mover.GetStats().Status.FlankTurnsLeft(), Case->ExpectedFlankDelay);
    TestFalse(TEXT("A displaced ally is never delayed"), Fixture.IsAnyAllyFlankDelayed());
    return true;
}
