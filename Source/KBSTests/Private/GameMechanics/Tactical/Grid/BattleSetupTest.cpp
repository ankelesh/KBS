#include "Misc/AutomationTest.h"
#include "GameplayTypes/TeamFormation.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "GameMechanics/Units/UnitGridMetadata.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FBattlePlacementCoordinatesTest,
    "KBS.Grid.BattleSetup.PlacementCoordinates",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FBattlePlacementCoordinatesTest::RunTest(const FString& Parameters)
{
    for (const ETeamSide Side : { ETeamSide::Attacker, ETeamSide::Defender })
    {
        for (int32 Lane = 0; Lane < FBattleUnitPlacement::Lanes; ++Lane)
        {
            const FTacCoordinates Front = FBattleUnitPlacement{nullptr, Lane, FBattleUnitPlacement::FrontRank}.ToGridCoordinates(Side);
            const FTacCoordinates Rear = FBattleUnitPlacement{nullptr, Lane, FBattleUnitPlacement::RearRank}.ToGridCoordinates(Side);

            TestTrue("Front cell is deployable", Front.IsValidCell() && !Front.IsFlankCell());
            TestTrue("Rear cell is deployable", Rear.IsValidCell() && !Rear.IsFlankCell());
            TestTrue("Front is nearer the center row",
                FMath::Abs(Front.Row - FGridConstants::CenterRow) < FMath::Abs(Rear.Row - FGridConstants::CenterRow));
            // A 2-cell unit anchored in front must extend into the rear cell
            TestTrue("Extra cell of a front unit is the rear cell",
                GetExtraCellCoords(Front, FUnitGridMetadata::DefaultOrientationForTeam(Side)) == Rear);
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FTeamFormationTest,
    "KBS.Grid.BattleSetup.Formation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FTeamFormationTest::RunTest(const FString& Parameters)
{
    UUnitDefinition* Small = NewObject<UUnitDefinition>();
    UUnitDefinition* Large = NewObject<UUnitDefinition>();
    Large->UnitSize = 2;

    FTeamFormation Formation;
    TestTrue("Small unit placed", Formation.TryPlace(Small, 0, 0));
    TestTrue("Same unit placed behind itself", Formation.TryPlace(Small, 0, 1));
    TestFalse("Two copies are not one large unit", Formation.IsLaneSpanned(0));
    TestEqual("Both copies are deployed", Formation.BuildPlacements().Num(), 2);
    TestFalse("Occupied cell rejected", Formation.TryPlace(Small, 0, 0));
    TestFalse("Large needs an empty lane", Formation.TryPlace(Large, 0, 0));

    TestTrue("Large placed via rear cell", Formation.TryPlace(Large, 1, 1));
    TestTrue("Lane spanned", Formation.IsLaneSpanned(1));
    TestFalse("Nothing fits beside a large unit", Formation.TryPlace(Small, 1, 0));

    const TArray<FBattleUnitPlacement> Placements = Formation.BuildPlacements();
    TestEqual("Large unit deployed once", Placements.Num(), 3);
    TestEqual("Large unit anchored in front", Placements.Last().Rank, 0);

    Formation.Remove(1, 1);
    TestTrue("Removing either cell frees the lane", Formation.GetUnit(1, 0) == nullptr);
    return true;
}
