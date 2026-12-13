#include "MovementBoardFixture.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogAbilitySteps.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacCombatSubsystem.h"
#include "GameMechanics/Units/Combat/Weapon.h"
#include "GameMechanics/Units/Combat/WeaponDataAsset.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FHealHitRecordTest,
    "KBS.Combat.HealIsNotAHit",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FHealHitRecordTest::RunTest(const FString& Parameters)
{
    using namespace KbsMovementTest;

    const FBoards Boards = { .Ground = {{
        { {},  {},  {},  {},  {} },
        { {},  {},  {},  {},  {} },
        { {},  {},  {},  {},  {} },
        { {},  M,   A,   {},  {} },
        { {},  {},  {},  {},  {} },
    }} };

    struct FCase
    {
        const TCHAR* Name;
        EMagnitudePolicy Policy;
        bool bReaction;
    };
    const FCase Cases[] = {
        { TEXT("Damage"), EMagnitudePolicy::Damage, true },
        { TEXT("Heal"), EMagnitudePolicy::Heal, false },
    };

    for (const auto& [Name, Policy, bReaction] : Cases)
    {
        const FBoardFixture Fixture(Boards);
        AUnit& Caster = Fixture.GetMover();
        const TArray<AUnit*> Targets = Fixture.GetTargeting().GetValidTargetUnits(
            &Caster, ETargetReach::AnyFriendly, false);
        AUnit* const* Ally = Targets.FindByPredicate([&](const AUnit* Unit) { return Unit != &Caster; });
        checkf(Ally, TEXT("No ally on the board"));
        // Wounded, so a heal has room to land and a hit does not kill
        (*Ally)->ChangeUnitHP(-50);

        FWeaponData Weapon;
        Weapon.OverridePolicy = EDescriptorOverridePolicy::InlineOnly;
        Weapon.InlineDescriptor.MagnitudePolicy = Policy;
        Weapon.InlineDescriptor.bGuaranteedHit = true;
        Weapon.InlineDescriptor.BaseStats.BaseMagnitude.InitFromBase(10);
        Weapon.InlineDescriptor.BaseStats.DamageSources.InitFromBase({ EDamageSource::Physical });
        UUnitDefinition* Definition = NewObject<UUnitDefinition>();
        Definition->DefaultWeapons.Add(Weapon);
        Caster.SetUnitDefinition(Definition);

        UTacCombatSubsystem* Combat = Caster.GetWorld()->GetSubsystem<UTacCombatSubsystem>();
        const TArray<FCombatHitResult> Results =
            Combat->ResolveAttack(&Caster, { *Ally }, Caster.GetWeapons()[0]->GetDescriptor());
        const FTacLogCombatStep Step = FTacLogCombatStep::Make(Caster.GetUnitID(),
            Caster.GetGridMetadata().Coords, (*Ally)->GetUnitID(), Results, FGameplayTag());

        if (!TestEqual(FString::Printf(TEXT("%s: records"), Name), Step.HitRecords.Num(), 1))
            continue;
        TestEqual(FString::Printf(TEXT("%s: heal flag"), Name),
            Step.HitRecords[0].IsHeal(), Policy == EMagnitudePolicy::Heal);
        TestEqual(FString::Printf(TEXT("%s: hit reaction"), Name), Step.HitRecords[0].CausesHitReaction(), bReaction);
    }
    return true;
}
