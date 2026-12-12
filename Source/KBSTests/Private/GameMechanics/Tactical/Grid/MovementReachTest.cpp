#include "MovementBoardFixture.h"

namespace KbsMovementTest
{
    struct FReachCase
    {
        const TCHAR* Name;
        EMovementPattern Pattern;
        EMovementLayer MovementLayer = EMovementLayer::Ground;
        EAllyStatus AllyStatus = EAllyStatus::Free;
        FBoards Setup;
        FBoards Expected;
    };

    static const FReachCase ReachCases[] =
    {
        {
            .Name = TEXT("Orthogonal_Open"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
                { {},  X,   {},  X,   {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("Orthogonal_SwapsAlly_BlockedByEnemy"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  E,   {},  {} },
                { {},  A,   M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   {},  X,   {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("Orthogonal_Surrounded"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  E,   {},  {} },
                { {},  E,   M,   E,   {} },
                { {},  {},  E,   {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("Linear_Open"),
            .Pattern = EMovementPattern::Linear,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("Linear_SwapsAlly_BlockedByEnemy"),
            .Pattern = EMovementPattern::Linear,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  A,   {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  E,   {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("AnyToAny_Open"),
            .Pattern = EMovementPattern::AnyToAny,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { X,   X,   X,   X,   X  },
                { X,   X,   X,   X,   X  },
                { {},  X,   X,   X,   {} },
                { X,   X,   {},  X,   X  },
                { X,   X,   X,   X,   X  },
            }} },
        },
        {
            .Name = TEXT("AnyToAny_Crowded"),
            .Pattern = EMovementPattern::AnyToAny,
            .Setup = { .Ground = {{
                { {},  {},  {},  A2,  {} },
                { {},  A,   E,   A2,  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { X,   X,   X,   {},  X  },
                { X,   X,   {},  {},  X  },
                { {},  X,   X,   X,   {} },
                { X,   X,   {},  X,   X  },
                { X,   X,   X,   X,   X  },
            }} },
        },
        {
            .Name = TEXT("Swap_Refused_PinnedAlly"),
            .Pattern = EMovementPattern::Orthogonal,
            .AllyStatus = EAllyStatus::Pinned,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  A,   M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
                { {},  {},  {},  X,   {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("Swap_Refused_TurnBlockedAlly"),
            .Pattern = EMovementPattern::Orthogonal,
            .AllyStatus = EAllyStatus::TurnBlocked,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  A,   M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
                { {},  {},  {},  X,   {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("Swap_Refused_FlankDelayedAlly"),
            .Pattern = EMovementPattern::Orthogonal,
            .AllyStatus = EAllyStatus::FlankDelayed,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  A,   M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
                { {},  {},  {},  X,   {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("Swap_Refused_TwoCellAlly"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  A2,  {},  {},  {} },
                { {},  A2,  M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
                { {},  {},  {},  X,   {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_Orthogonal_Open"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M2,  {},  {} },
                { {},  {},  M2,  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   X,   X,   {} },
                { {},  X,   {},  X,   {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_Orthogonal_NeverSwaps"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M2,  {},  {} },
                { {},  A,   M2,  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   X,   {} },
                { {},  {},  {},  X,   {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_Linear_Open"),
            .Pattern = EMovementPattern::Linear,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M2,  {},  {} },
                { {},  {},  M2,  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("Air_SwapsWithinLayer"),
            .Pattern = EMovementPattern::Orthogonal,
            .MovementLayer = EMovementLayer::Air,
            .Setup = { .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  A,   M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  X,   {},  {} },
                { {},  X,   {},  X,   {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        {
            .Name = TEXT("CrossLayer_NeverSwaps"),
            .Pattern = EMovementPattern::Orthogonal,
            .MovementLayer = EMovementLayer::CrossLayer,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  M,   {},  {} },
                { {},  {},  {},  {},  {} },
            }}, .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  E,   {},  {} },
                { {},  {},  {},  A,   {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   X,   {},  {} },
                { {},  {},  X,   {},  {} },
            }} },
        },
        // The rear is offered beside the entrance: stopping there first would waste a move
        {
            .Name = TEXT("Flank_LeftSide"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   {},  {},  {} },
                { X,   {},  X,   {},  {} },
                { X,   X,   {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("Flank_RightSide"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  M,   {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  X,   {} },
                { {},  {},  X,   {},  X  },
                { {},  {},  {},  X,   X  },
            }} },
        },
        {
            .Name = TEXT("Flank_Linear"),
            .Pattern = EMovementPattern::Linear,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   {},  {},  {} },
                { X,   {},  {},  {},  {} },
                { X,   X,   {},  {},  {} },
            }} },
        },
        // Entrance and rear are offered from the whole side column, however far the mover is
        {
            .Name = TEXT("Flank_ReachedFromAnyRowOfSideColumn"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  X,   {},  {} },
                { {},  X,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { X,   {},  {},  {},  {} },
                { X,   {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("Flank_Occupied_NeverSwaps"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { A,   M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   {},  {},  {} },
                { {},  {},  X,   {},  {} },
                { X,   X,   {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("Flank_AnyToAny_AllyOnFlank_NeverSwaps"),
            .Pattern = EMovementPattern::AnyToAny,
            .Setup = { .Ground = {{
                { {}, {}, {}, {}, {} },
                { {}, {}, {}, {}, {} },
                { {}, {}, {}, {}, {} },
                { A,  {}, M,  {}, {} },
                { {}, {}, {}, {}, {} },
            }} },
            .Expected = { .Ground = {{
                { X,  X,  X,  X,  X },
                { X,  X,  X,  X,  X },
                { {}, X,  X,  X,  {} },
                { {}, X,  {}, X,  X },
                { X,  X,  X,  X,  X },
            }} },
        },
        {
            .Name = TEXT("Flank_AnyToAny_FromFlank_NeverSwaps"),
            .Pattern = EMovementPattern::AnyToAny,
            .Setup = { .Ground = {{
                { {}, {}, {}, {}, {} },
                { {}, {}, {}, {}, {} },
                { {}, {}, {}, {}, {} },
                { M,  {}, A,  {}, {} },
                { {}, {}, {}, {}, {} },
            }} },
            .Expected = { .Ground = {{
                { X,  X,  X,  X,  X },
                { X,  X,  X,  X,  X },
                { {}, X,  X,  X,  {} },
                { {}, X,  {}, X,  X },
                { X,  X,  X,  X,  X },
            }} },
        },
        {
            .Name = TEXT("Flank_Orthogonal_FromFlank_NeverSwaps"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {}, {}, {}, {}, {} },
                { {}, {}, {}, {}, {} },
                { {}, {}, {}, {}, {} },
                { M,  A,  {}, {}, {} },
                { {}, {}, {}, {}, {} },
            }} },
            .Expected = { .Ground = {{
                { {}, {}, {}, {}, {} },
                { {}, {}, {}, {}, {} },
                { {}, {}, {}, {}, {} },
                { {}, {}, {}, {}, {} },
                { X,  {}, {}, {}, {} },
            }} },
        },
        {
            .Name = TEXT("Flank_EntranceToRear"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   {},  {},  {} },
                { X,   {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_LeavingFlank_ExtraCellFree"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M2,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   {},  {},  {} },
                { X,   {},  {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_LeavingFlank_ExtraCellBlocked"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  A,   {},  {},  {} },
                { M2,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { X,   {},  {},  {},  {} },
            }} },
        },
        // No room for the tail on the attacker's back row
        {
            .Name = TEXT("TwoCell_LeavingFlank_ExtraCellOffGrid"),
            .Pattern = EMovementPattern::AnyToAny,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M2,  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { X,   {},  {},  {},  X  },
                { X,   X,   X,   X,   X  },
                { {},  X,   X,   X,   {} },
                { {},  X,   X,   X,   X  },
                { X,   X,   X,   X,   X  },
            }} },
        },
        {
            .Name = TEXT("Flank_BesideEntrance_RearOccupied"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M,   {},  {},  {} },
                { A,   {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   {},  {},  {} },
                { X,   {},  X,   {},  {} },
                { {},  X,   {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("TwoCell_Flank_BesideEntrance"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M2,  {},  {},  {} },
                { {},  M2,  {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   X,   {},  {} },
                { X,   {},  X,   {},  {} },
                { X,   X,   {},  {},  {} },
            }} },
        },
        // A move within the air layer never lands
        {
            .Name = TEXT("Air_FlankColumnStaysInAir"),
            .Pattern = EMovementPattern::Orthogonal,
            .MovementLayer = EMovementLayer::Air,
            .Setup = { .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  M,   {},  {},  {} },
                { {},  {},  {},  {},  {} },
            }} },
            .Expected = { .Air = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  X,   {},  {},  {} },
                { X,   {},  X,   {},  {} },
                { X,   X,   {},  {},  {} },
            }} },
        },
        {
            .Name = TEXT("Flank_RearToEntrance"),
            .Pattern = EMovementPattern::Orthogonal,
            .Setup = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { M,   {},  {},  {},  {} },
            }} },
            .Expected = { .Ground = {{
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { {},  {},  {},  {},  {} },
                { X,   {},  {},  {},  {} },
                { {},  X,   {},  {},  {} },
            }} },
        },
    };
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(
    FMovementReachTest,
    "KBS.Grid.Movement.Reach",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

void FMovementReachTest::GetTests(TArray<FString>& OutBeautifiedNames, TArray<FString>& OutTestCommands) const
{
    for (const auto& Case : KbsMovementTest::ReachCases)
    {
        OutBeautifiedNames.Add(Case.Name);
        OutTestCommands.Add(Case.Name);
    }
}

bool FMovementReachTest::RunTest(const FString& Parameters)
{
    using namespace KbsMovementTest;
    const FReachCase* Case = Algo::FindByPredicate(ReachCases,
        [&](const FReachCase& Candidate) { return Parameters == Candidate.Name; });
    if (!TestNotNull(TEXT("Known case"), Case))
        return false;

    const FBoardFixture Fixture(Case->Setup, Case->AllyStatus);

    FTargetingDescriptor Targeting;
    Targeting.Strategy = ETargetingStrategy::Movement;
    Targeting.MovementPattern = Case->Pattern;
    Targeting.MovementLayer = Case->MovementLayer;

    FBoards Actual;
    const TArray<FTacCoordinates> Offered = Fixture.GetTargeting().GetValidTargetCells(&Fixture.GetMover(), Targeting);
    for (const FTacCoordinates& Cell : Offered)
        Actual.Get(Cell.Layer).Cells[Cell.Row][Cell.Col] = X;

    if (!SameBoards(Actual, Case->Expected))
        AddError(FString::Printf(TEXT("Setup:%s\nExpected:%s\nActual:%s"),
            *ToText(Case->Setup), *ToText(Case->Expected), *ToText(Actual)));

    TestEqual(TEXT("HasAnyValidTargets agrees with the offered cells"),
        Fixture.GetTargeting().HasAnyValidTargets(&Fixture.GetMover(), Targeting), !Offered.IsEmpty());
    return true;
}
