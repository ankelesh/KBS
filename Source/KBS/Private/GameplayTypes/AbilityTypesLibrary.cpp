#include "GameplayTypes/AbilityTypesLibrary.h"
#include "GameplayTypes/TargetingDescriptor.h"
#include "GameMechanics/Tactical/Grid/Components/GridHighlightComponent.h"

FString UAbilityTypesLibrary::TargetReachToString(ETargetReach Reach)
{
	static const TMap<ETargetReach, FString> TargetReachStrings = {
		{ ETargetReach::None, TEXT("None") },
		{ ETargetReach::Self, TEXT("Self") },
		{ ETargetReach::ClosestEnemies, TEXT("Closest Enemies") },
		{ ETargetReach::AnyEnemy, TEXT("Any Enemy") },
		{ ETargetReach::AllEnemies, TEXT("All Enemies") },
		{ ETargetReach::Area, TEXT("Area") },
		{ ETargetReach::AnyFriendly, TEXT("Any Friendly") },
		{ ETargetReach::AllFriendlies, TEXT("All Friendlies") },
		{ ETargetReach::EmptyCell, TEXT("Empty Cell") },
		{ ETargetReach::EmptyCellOrFriendly, TEXT("Empty Cell Or Friendly") },
		{ ETargetReach::AnyCorpse, TEXT("Any Corpse") },
		{ ETargetReach::FriendlyCorpse, TEXT("Friendly Corpse") },
		{ ETargetReach::EnemyCorpse, TEXT("Enemy Corpse") },
		{ ETargetReach::AnyNonBlockedCorpse, TEXT("Any Non-Blocked Corpse") },
		{ ETargetReach::FriendlyNonBlockedCorpse, TEXT("Friendly Non-Blocked Corpse") },
		{ ETargetReach::EnemyNonBlockedCorpse, TEXT("Enemy Non-Blocked Corpse") }
	};
	const FString* Found = TargetReachStrings.Find(Reach);
	return Found ? *Found : TEXT("Unknown");
}

FString UAbilityTypesLibrary::DamageSourceToString(const EDamageSource Source)
{
	switch (Source)
	{
	case EDamageSource::None: return TEXT("None");
	case EDamageSource::Physical: return TEXT("Physical");
	case EDamageSource::Fire: return TEXT("Fire");
	case EDamageSource::Earth: return TEXT("Earth");
	case EDamageSource::Air: return TEXT("Air");
	case EDamageSource::Water: return TEXT("Water");
	case EDamageSource::Life: return TEXT("Life");
	case EDamageSource::Death: return TEXT("Death");
	case EDamageSource::Mind: return TEXT("Mind");
	default: return TEXT("Unknown");
	}
}

EHighlightType UAbilityTypesLibrary::TargetingToHighlightType(FTargetingDescriptor Desc)
{
	if (Desc.Strategy == ETargetingStrategy::Movement || Desc.Strategy == ETargetingStrategy::EmptyCell)
		return EHighlightType::Movement;
	if (Desc.Strategy == ETargetingStrategy::Self)
		return EHighlightType::CurrentSelected;
	if (Desc.Affiliation == ETargetAffiliation::Friendly)
		return EHighlightType::Friendly;
	return EHighlightType::Attack;
}

EHighlightType UAbilityTypesLibrary::TargetReachToHighlightType(ETargetReach Reach)
{
	switch (Reach)
	{
	case ETargetReach::GroundMove:
	case ETargetReach::TeleportMovement:
	case ETargetReach::Fly:
	case ETargetReach::FlyChangeLayer:
	case ETargetReach::RestrictedFly:
	case ETargetReach::RestrictedFlyChangeLayer:
		return EHighlightType::Movement;

	case ETargetReach::AnyFriendly:
	case ETargetReach::AllFriendlies:
	case ETargetReach::EmptyCellOrFriendly:
	case ETargetReach::FriendlyCorpse:
	case ETargetReach::FriendlyNonBlockedCorpse:
		return EHighlightType::Friendly;

	case ETargetReach::EmptyCell:
		return EHighlightType::Movement;

	case ETargetReach::Self:
		return EHighlightType::CurrentSelected;

	// All enemy-targeting abilities
	case ETargetReach::ClosestEnemies:
	case ETargetReach::AnyEnemy:
	case ETargetReach::AllEnemies:
	case ETargetReach::Area:
	case ETargetReach::AnyCorpse:
	case ETargetReach::EnemyCorpse:
	case ETargetReach::AnyNonBlockedCorpse:
	case ETargetReach::EnemyNonBlockedCorpse:
	default:
		return EHighlightType::Attack;
	}
}
