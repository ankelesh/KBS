#pragma once
#include "GameplayTypes/TargetingDescriptor.h"

class AUnit;
struct FTacCoordinates;
struct FUnitGridMetadata;
struct FUnitStatusContainer;

namespace QueryPredicates
{
	typedef TFunction<bool(const AUnit* /* Source unit */, const AUnit* /* Occupant unit */,
						  const FTacCoordinates& /* Passed coord */)> FCellFilterPredicate;
	typedef TFunction<bool(const FTacCoordinates& /* Passed coord */, bool /* Is blocked */, const AUnit* /* Top corpse */,
						  int32 /* Num corpses */)> FCorpseFilterPredicate;

	// Non-owning views for queries that invoke the predicate and do not store it
	using FCellFilterRef = TFunctionRef<bool(const AUnit*, const AUnit*, const FTacCoordinates&)>;
	using FCorpseFilterRef = TFunctionRef<bool(const FTacCoordinates&, bool, const AUnit*, int32)>;
}


namespace TargetingPredicates
{
	// Swap rule shared by targeting and movement: same team, same layer, both single-cell,
	// and the displaced unit is able to move.
	KBS_API bool CanSwap(const FUnitGridMetadata& Mover, const FUnitGridMetadata& Occupant,
	                     const FUnitStatusContainer& OccupantStatus);

	// Valid movement cell on any layer: empty, or held by a unit the mover can swap with
	bool MovePredicate(const AUnit* SourceUnit, const AUnit* Occupant, const FTacCoordinates& Cell);

	bool EmptyCellPredicate(const AUnit* SourceUnit, const AUnit* Occupant, const FTacCoordinates& Cell);
	bool EmptyNotFlankPredicate(const AUnit* SourceUnit, const AUnit* Occupant, const FTacCoordinates& Cell);

	QueryPredicates::FCellFilterPredicate AffiliationPredicateFactory(const FTargetingDescriptor& Desc);

	QueryPredicates::FCorpseFilterPredicate CorpseAffiliationPredicateFactory(
		AUnit* SourceUnit, const FTargetingDescriptor& Desc);
}
