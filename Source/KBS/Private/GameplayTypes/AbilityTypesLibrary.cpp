#include "GameplayTypes/AbilityTypesLibrary.h"
#include "GameplayTypes/TargetingDescriptor.h"
#include "GameMechanics/Tactical/Grid/Components/GridHighlightComponent.h"

#define LOCTEXT_NAMESPACE "AbilityTypes"

FText UAbilityTypesLibrary::GetDamageSourceText(const EDamageSource Value)
{
	switch (Value)
	{
	case EDamageSource::None: return LOCTEXT("DamageSource_None", "None");
	case EDamageSource::Physical: return LOCTEXT("DamageSource_Physical", "Physical");
	case EDamageSource::Fire: return LOCTEXT("DamageSource_Fire", "Fire");
	case EDamageSource::Earth: return LOCTEXT("DamageSource_Earth", "Earth");
	case EDamageSource::Air: return LOCTEXT("DamageSource_Air", "Air");
	case EDamageSource::Water: return LOCTEXT("DamageSource_Water", "Water");
	case EDamageSource::Life: return LOCTEXT("DamageSource_Life", "Life");
	case EDamageSource::Death: return LOCTEXT("DamageSource_Death", "Death");
	case EDamageSource::Mind: return LOCTEXT("DamageSource_Mind", "Mind");
	}
	checkf(false, TEXT("UAbilityTypesLibrary::GetDamageSourceText: unknown value %d"), static_cast<int32>(Value));
	return FText::GetEmpty();
}

FText UAbilityTypesLibrary::GetTargetReachText(const ETargetReach Value)
{
	switch (Value)
	{
	case ETargetReach::None: return LOCTEXT("TargetReach_None", "None");
	case ETargetReach::Self: return LOCTEXT("TargetReach_Self", "Self");
	case ETargetReach::ClosestEnemies: return LOCTEXT("TargetReach_ClosestEnemies", "Closest Enemies");
	case ETargetReach::AnyEnemy: return LOCTEXT("TargetReach_AnyEnemy", "Any Enemy");
	case ETargetReach::AllEnemies: return LOCTEXT("TargetReach_AllEnemies", "All Enemies");
	case ETargetReach::Area: return LOCTEXT("TargetReach_Area", "Area");
	case ETargetReach::AreaFriendly: return LOCTEXT("TargetReach_AreaFriendly", "Area Friendly");
	case ETargetReach::AreaEnemy: return LOCTEXT("TargetReach_AreaEnemy", "Area with enemies");
	case ETargetReach::AnyFriendly: return LOCTEXT("TargetReach_AnyFriendly", "Any Friendly");
	case ETargetReach::AllFriendlies: return LOCTEXT("TargetReach_AllFriendlies", "All Friendlies");
	case ETargetReach::EmptyCell: return LOCTEXT("TargetReach_EmptyCell", "Empty Cell");
	case ETargetReach::EmptyCellOrFriendly: return LOCTEXT("TargetReach_EmptyCellOrFriendly", "Empty Cell Or Friendly");
	case ETargetReach::GroundMove: return LOCTEXT("TargetReach_GroundMove", "Ground Move");
	case ETargetReach::TeleportMovement: return LOCTEXT("TargetReach_TeleportMovement", "Teleport Movement");
	case ETargetReach::Fly: return LOCTEXT("TargetReach_Fly", "Fly");
	case ETargetReach::FlyChangeLayer: return LOCTEXT("TargetReach_FlyChangeLayer", "Fly Change Layer");
	case ETargetReach::RestrictedFly: return LOCTEXT("TargetReach_RestrictedFly", "Restricted Fly");
	case ETargetReach::RestrictedFlyChangeLayer: return LOCTEXT("TargetReach_RestrictedFlyChangeLayer", "Restricted Fly Change Layer");
	case ETargetReach::AnyCorpse: return LOCTEXT("TargetReach_AnyCorpse", "Any Corpse");
	case ETargetReach::FriendlyCorpse: return LOCTEXT("TargetReach_FriendlyCorpse", "Friendly Corpse");
	case ETargetReach::EnemyCorpse: return LOCTEXT("TargetReach_EnemyCorpse", "Enemy Corpse");
	case ETargetReach::AnyNonBlockedCorpse: return LOCTEXT("TargetReach_AnyNonBlockedCorpse", "Any Non-Blocked Corpse");
	case ETargetReach::FriendlyNonBlockedCorpse: return LOCTEXT("TargetReach_FriendlyNonBlockedCorpse", "Friendly Non-Blocked Corpse");
	case ETargetReach::EnemyNonBlockedCorpse: return LOCTEXT("TargetReach_EnemyNonBlockedCorpse", "Enemy Non-Blocked Corpse");
	case ETargetReach::AnyUnit: return LOCTEXT("TargetReach_AnyUnit", "Any Unit");
	case ETargetReach::AllUnits: return LOCTEXT("TargetReach_AllUnits", "All Units");
	case ETargetReach::ClosestFriendly: return LOCTEXT("TargetReach_ClosestFriendly", "Closest Friendly");
	case ETargetReach::EmptyCellOrEnemy: return LOCTEXT("TargetReach_EmptyCellOrEnemy", "Empty Cell Or Enemy");
	}
	checkf(false, TEXT("UAbilityTypesLibrary::GetTargetReachText: unknown value %d"), static_cast<int32>(Value));
	return FText::GetEmpty();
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

#undef LOCTEXT_NAMESPACE
