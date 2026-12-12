#include "MovementBoardFixture.h"
#include "GameMechanics/Tactical/DamageCalculation.h"
#include "GameMechanics/Units/Combat/Weapon.h"
#include "GameMechanics/Units/Combat/WeaponDataAsset.h"

namespace KbsFlankLayerTest
{
    using namespace KbsMovementTest;

    constexpr int32 WeaponDamage = 10;
    constexpr int32 FlankDamage = 15;

    FWeaponData MakeWeapon(ETargetReach Reach)
    {
        FWeaponData Weapon;
        Weapon.OverridePolicy = EDescriptorOverridePolicy::InlineOnly;
        FCombatDescriptorStats& Stats = Weapon.InlineDescriptor.BaseStats;
        Stats.TargetReach = Reach;
        Stats.BaseMagnitude.InitFromBase(WeaponDamage);
        Stats.DamageSources.InitFromBase({ EDamageSource::Physical });
        return Weapon;
    }

    // Board units carry no weapons, so each test arms the mover itself
    void Arm(AUnit& Unit, ETargetReach Reach)
    {
        UUnitDefinition* Definition = NewObject<UUnitDefinition>();
        Definition->DefaultWeapons.Add(MakeWeapon(Reach));
        Unit.SetUnitDefinition(Definition);
    }

    AUnit& UnitAt(const FBoardFixture& Fixture, const FTacCoordinates& Cell)
    {
        const TArray<AUnit*> Units = Fixture.GetTargeting().GetValidTargetUnits(
            &Fixture.GetMover(), ETargetReach::AnyEnemy, false);
        AUnit* const* Found = Units.FindByPredicate(
            [&](const AUnit* Unit) { return Unit->GetGridMetadata().Coords == Cell; });
        checkf(Found, TEXT("No enemy at [%d,%d]"), Cell.Row, Cell.Col);
        return **Found;
    }

    const FBoards GroundMoverAirEnemy = {
        .Ground = {{
            { {},  {},  {},  {},  {} },
            { {},  {},  {},  {},  {} },
            { {},  {},  {},  {},  {} },
            { {},  {},  M,   {},  {} },
            { {},  {},  {},  {},  {} },
        }},
        .Air = {{
            { {},  {},  {},  {},  {} },
            { {},  {},  {},  {},  {} },
            { {},  {},  E,   {},  {} },
            { {},  {},  {},  {},  {} },
            { {},  {},  {},  {},  {} },
        }},
    };

    const FBoards AirMoverGroundEnemy = { .Ground = GroundMoverAirEnemy.Air, .Air = GroundMoverAirEnemy.Ground };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FFlankMeleeAcrossLayersTest,
    "KBS.Grid.Layers.MeleeNeverCrosses",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FFlankMeleeAcrossLayersTest::RunTest(const FString& Parameters)
{
    using namespace KbsFlankLayerTest;

    struct FCase
    {
        const TCHAR* Name;
        FBoards Boards;
        FTacCoordinates EnemyCell;
    };
    // The swapped boards keep the markers, so M is in the air and E on the ground in the second case
    const FCase Cases[] = {
        { TEXT("Ground attacks air"), GroundMoverAirEnemy, FTacCoordinates(2, 2, ETacGridLayer::Air) },
        { TEXT("Air attacks ground"), AirMoverGroundEnemy, FTacCoordinates(2, 2, ETacGridLayer::Ground) },
    };

    for (const auto& [Name, Boards, EnemyCell] : Cases)
    {
        const FBoardFixture Fixture(Boards);
        AUnit& Attacker = Fixture.GetMover();
        AUnit& Target = UnitAt(Fixture, EnemyCell);
        Arm(Attacker, ETargetReach::ClosestEnemies);

        TestEqual(FString::Printf(TEXT("%s: melee targets offered"), Name),
            Fixture.GetTargeting().GetValidTargetUnits(&Attacker, ETargetReach::ClosestEnemies, false).Num(), 0);
        TestNull(FString::Printf(TEXT("%s: melee weapon selected"), Name),
            FDamageCalculation::SelectWeaponForTarget(&Attacker, &Target));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FFlankAirCellDamageTest,
    "KBS.Grid.Layers.FlankBonusOnGroundOnly",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FFlankAirCellDamageTest::RunTest(const FString& Parameters)
{
    using namespace KbsFlankLayerTest;

    const FBoard OnFlank = {{
        { {},  {},  {},  {},  {} },
        { {},  {},  {},  {},  {} },
        { {},  {},  E,   {},  {} },
        { M,   {},  {},  {},  {} },
        { {},  {},  {},  {},  {} },
    }};

    struct FCase
    {
        const TCHAR* Name;
        FBoards Boards;
        FTacCoordinates EnemyCell;
        int32 ExpectedDamage;
    };
    const FCase Cases[] = {
        { TEXT("Ground flank"), { .Ground = OnFlank }, FTacCoordinates(2, 2, ETacGridLayer::Ground), FlankDamage },
        { TEXT("Air flank column"), { .Air = OnFlank }, FTacCoordinates(2, 2, ETacGridLayer::Air), WeaponDamage },
    };

    for (const auto& [Name, Boards, EnemyCell, ExpectedDamage] : Cases)
    {
        const FBoardFixture Fixture(Boards);
        AUnit& Attacker = Fixture.GetMover();
        AUnit& Target = UnitAt(Fixture, EnemyCell);
        Arm(Attacker, ETargetReach::AnyEnemy);

        UWeapon* Weapon = FDamageCalculation::SelectWeaponForTarget(&Attacker, &Target);
        if (!TestNotNull(FString::Printf(TEXT("%s: weapon selected"), Name), Weapon))
            continue;
        TestEqual(Name,
            FDamageCalculation::CalculateDamage(&Attacker, Weapon->GetDescriptor(), &Target).Damage, ExpectedDamage);
    }
    return true;
}
