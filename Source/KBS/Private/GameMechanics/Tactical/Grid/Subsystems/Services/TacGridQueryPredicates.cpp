#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacGridQueryPredicates.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/UnitGridMetadata.h"
#include "GameMechanics/Units/Stats/UnitStatusContainer.h"
#include "GameplayTypes/FlankRules.h"

namespace TargetingPredicates
{
	bool CanSwap(const FUnitGridMetadata& Mover, const FUnitGridMetadata& Occupant,
	             const FUnitStatusContainer& OccupantStatus)
	{
		return !Mover.IsMultiCell() && !Occupant.IsMultiCell()
			&& !Occupant.IsEnemy(Mover)
			&& Occupant.Coords.Layer == Mover.Coords.Layer
			&& !FFlankRules::IsFlankPosition(Mover.Coords)
			&& !FFlankRules::IsFlankPosition(Occupant.Coords)
			&& OccupantStatus.CanMove()
			&& !OccupantStatus.IsFlankDelayed();
	}

	bool MovePredicate(const AUnit* SourceUnit, const AUnit* Occupant, const FTacCoordinates& Cell)
	{
		if (!Occupant)
			return true;
		check(!Occupant->IsDead());
		return Occupant != SourceUnit
			&& CanSwap(SourceUnit->GetGridMetadata(), Occupant->GetGridMetadata(), Occupant->GetStats().Status);
	}

	bool EmptyCellPredicate(const AUnit* SourceUnit, const AUnit* Occupant, const FTacCoordinates& Cell)
	{
		return !Occupant;
	}

	bool EmptyNotFlankPredicate(const AUnit* SourceUnit, const AUnit* Occupant, const FTacCoordinates& Cell)
	{
		return !Occupant && !Cell.IsFlankCell();
	}

	QueryPredicates::FCellFilterPredicate AffiliationPredicateFactory(const FTargetingDescriptor& Desc)
	{
		const ETargetAffiliation Filter = Desc.Affiliation;
		const bool bAllowEmpty = Desc.bAllowEmpty;
		const bool bAllowFlank = Desc.bAllowFlank;
		const bool bAllowDelayed = (Desc.Strategy != ETargetingStrategy::Closest);
		return [=](const AUnit* SourceUnit, const AUnit* Occupant, const FTacCoordinates& Cell)
		{
			if (Cell.IsFlankCell() && !bAllowFlank)
				return false;
			if (Occupant)
			{
				if (!bAllowDelayed && Occupant->GetStats().Status.IsFlankDelayed())
					return false;
				switch (Filter)
				{
				case ETargetAffiliation::Enemy:
					return Occupant->GetGridMetadata().IsEnemy(SourceUnit->GetGridMetadata());
				case ETargetAffiliation::Friendly:
					return !Occupant->GetGridMetadata().IsEnemy(SourceUnit->GetGridMetadata());
				case ETargetAffiliation::Any:
				default:
					return true;
				}
			}

			return bAllowEmpty;
		};
	}

	QueryPredicates::FCorpseFilterPredicate CorpseAffiliationPredicateFactory(
		AUnit* SourceUnit, const FTargetingDescriptor& Desc)
	{
		const ETargetAffiliation Filter = Desc.Affiliation;
		const bool bAllowBlocked = Desc.bAllowCoveredCorpse;
		return [=](const FTacCoordinates& Coords, bool bIsBlocked, const AUnit* TopCorpse,
		           int32 CorpseNum) -> bool
		{
			if (!TopCorpse || (bIsBlocked && !bAllowBlocked))
				return false;
			switch (Filter)
			{
			case ETargetAffiliation::Enemy:
				return SourceUnit->GetGridMetadata().IsEnemy(TopCorpse->GetGridMetadata());
			case ETargetAffiliation::Friendly:
				return !SourceUnit->GetGridMetadata().IsEnemy(TopCorpse->GetGridMetadata());
			case ETargetAffiliation::Any:
			default:
				return true;
			}
		};
	}
}
