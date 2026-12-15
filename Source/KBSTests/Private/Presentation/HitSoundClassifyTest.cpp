#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogAbilitySteps.h"
#include "Presentation/Tactical/Converters/CombatSoundActions.h"

using TacticalLogConverters::ClassifyHitSound;
using TacticalLogConverters::EHitSoundKind;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FHitSoundClassifyTest,
    "KBS.Presentation.HitSoundClassify",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter
)

bool FHitSoundClassifyTest::RunTest(const FString& Parameters)
{
    struct FCase
    {
        const TCHAR* Name;
        EHitOutcome Outcome;
        EMagnitudePolicy Policy;
        int32 Damage;
        EDamageSource WardSpent;
        EHitSoundKind Expected;
    };
    const FCase Cases[] = {
        { TEXT("Landed hit"),               EHitOutcome::Hit,       EMagnitudePolicy::Damage, 10, EDamageSource::None,     EHitSoundKind::Impact },
        { TEXT("Miss"),                     EHitOutcome::Miss,      EMagnitudePolicy::Damage, 0,  EDamageSource::None,     EHitSoundKind::Miss },
        { TEXT("Heal"),                     EHitOutcome::Hit,       EMagnitudePolicy::Heal,   10, EDamageSource::None,     EHitSoundKind::Heal },
        { TEXT("Ward spent"),               EHitOutcome::Hit,       EMagnitudePolicy::Damage, 0,  EDamageSource::Fire,     EHitSoundKind::Ward },
        { TEXT("Ward spent, some damage"),  EHitOutcome::Hit,       EMagnitudePolicy::Damage, 5,  EDamageSource::Fire,     EHitSoundKind::Ward },
        { TEXT("Damage policy, 0 damage"),  EHitOutcome::Hit,       EMagnitudePolicy::Damage, 0,  EDamageSource::None,     EHitSoundKind::Immune },
        { TEXT("Effect-only, 0 damage"),    EHitOutcome::Hit,       EMagnitudePolicy::None,   0,  EDamageSource::None,     EHitSoundKind::Impact },
        { TEXT("Heal for 0"),               EHitOutcome::Hit,       EMagnitudePolicy::Heal,   0,  EDamageSource::None,     EHitSoundKind::Heal },
        { TEXT("Outcome immune"),           EHitOutcome::Immune,    EMagnitudePolicy::Damage, 0,  EDamageSource::None,     EHitSoundKind::None },
        { TEXT("Outcome warded"),           EHitOutcome::Warded,    EMagnitudePolicy::Damage, 0,  EDamageSource::None,     EHitSoundKind::None },
        { TEXT("Outcome cancelled"),        EHitOutcome::Cancelled, EMagnitudePolicy::Damage, 0,  EDamageSource::None,     EHitSoundKind::None },
    };

    for (const auto& [Name, Outcome, Policy, Damage, WardSpent, Expected] : Cases)
    {
        FTacLogHitRecord Hit;
        Hit.Outcome = Outcome;
        Hit.MagnitudePolicy = Policy;
        Hit.DamageResult.Damage = Damage;
        Hit.DamageResult.WardSpent = WardSpent;
        TestEqual(Name, static_cast<int32>(ClassifyHitSound(Hit)), static_cast<int32>(Expected));
    }
    return true;
}
