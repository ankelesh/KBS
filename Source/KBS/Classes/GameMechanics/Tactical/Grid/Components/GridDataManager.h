#pragma once
#include "CoreMinimal.h"
#include "GameplayTypes/GridCoordinates.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacGridQueryPredicates.h"
#include "GridDataManager.generated.h"

class ATacBattleGrid;
class UUnitDefinition;
#if WITH_EDITOR
class UTacGridEditorInitializer;
#endif

// Flags selecting which unit storage locations to include in a query.
// OnField cells contain alive units by contract; Corpses contain dead units.
enum class EUnitQuerySource : uint8
{
	OnField = 0x01,
	OffField = 0x02,
	Corpses = 0x04,
	PendingDespawn = 0x08, // despawned but not yet finalized - presentation hasn't played the despawn action yet
};

ENUM_CLASS_FLAGS(EUnitQuerySource)

USTRUCT()
struct FCorpseStack
{
	GENERATED_BODY()
	UPROPERTY()
	TArray<TObjectPtr<AUnit>> Corpses;

	void Push(AUnit* Unit, const FVector& WorldLocation);
	AUnit* Pop();
	AUnit* Top() const;
	int32 Num() const { return Corpses.Num(); }
	bool IsEmpty() const { return Corpses.IsEmpty(); }
	const TArray<TObjectPtr<AUnit>>& GetAll() const { return Corpses; }

private:
	void SetCorpseVisibility(AUnit* Corpse, bool bVisible);
};

USTRUCT()
struct FGridRow
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere)
	TArray<TObjectPtr<AUnit>> Cells;
	UPROPERTY(EditAnywhere)
	TArray<FCorpseStack> CorpseStacks;

	FGridRow()
	{
		Cells.Init(nullptr, FGridConstants::GridSize);
		CorpseStacks.SetNum(FGridConstants::GridSize);
	}
};



UCLASS()
class KBS_API UGridDataManager : public UObject
{
	GENERATED_BODY()

public:
	void Initialize(ATacBattleGrid* InGrid);

	// Primary FTacCoordinates-based interface
	// bApplyVisuals=false: data-only placement; actor location/rotation are left to a presentation action
	bool PlaceUnit(AUnit* Unit, FTacCoordinates Coords, bool bApplyVisuals = true);
	AUnit* GetUnit(FTacCoordinates Coords) const;
	bool RemoveUnit(FTacCoordinates Coords);
	bool RemoveUnit(AUnit* Unit);

	// Convenience overloads (delegate to FTacCoordinates versions)
	bool PlaceUnit(AUnit* Unit, int32 Row, int32 Col, ETacGridLayer Layer);
	AUnit* GetUnit(int32 Row, int32 Col, ETacGridLayer Layer) const;
	bool RemoveUnit(int32 Row, int32 Col, ETacGridLayer Layer);
	bool IsUnitOnFlank(const AUnit* Unit) const;

	// Primitive: writes GridMetadata.Orientation only.
	void SetUnitOrientation(AUnit* Unit, EUnitOrientation Orientation);

	// Composed primitive: sets bOnFlank + drives orientation atomically.
	// Entry: orientation set from flank cell direction (requires Coords to already be the flank cell).
	// Exit:  1-cell → team default; 2-cell → orientation unchanged.
	void SetUnitOnFlank(AUnit* Unit, bool bOnFlank);
	FVector GetCellWorldLocation(FTacCoordinates Coords) const;
	// Cell floor location raised by half a cell: the volumetric centre, used as a projectile target.
	FVector GetCellCenterWorldLocation(FTacCoordinates Coords) const;

	UBattleTeam* GetTeamBySide(ETeamSide Side) const;
	UBattleTeam* GetAttackerTeam() const { return AttackerTeam; }
	UBattleTeam* GetDefenderTeam() const { return DefenderTeam; }
	UBattleTeam* GetPlayerTeam() const { return bPlayerIsAttacker ? AttackerTeam : DefenderTeam; }
	ATacBattleGrid* GetGrid() const { return Grid; }

	bool IsCellOccupied(FTacCoordinates Coords) const;
	// True if placing a multi-cell Unit at Primary would find its extra cell off the grid or held by another unit.
	// Flank cells compress units to one cell and are never blocked this way.
	bool IsExtraCellBlocked(const AUnit* Unit, FTacCoordinates Primary) const;
	TArray<FTacCoordinates> GetValidPlacementCells(ETacGridLayer Layer) const;
	// Iterates all cells in Layer; adds coords where Predicate returns true
	void FilterCells(AUnit* SourceUnit, ETacGridLayer Layer, QueryPredicates::FCellFilterRef Predicate,
	                 TArray<FTacCoordinates>& OutCells) const;
	bool TestCells(AUnit* SourceUnit, ETacGridLayer Layer, QueryPredicates::FCellFilterRef Predicate) const;
	void FilterCorpseCells(AUnit* SourceUnit, QueryPredicates::FCorpseFilterRef Predicate, TArray<FTacCoordinates>& OutCells) const;
	bool TestCorpseCells(AUnit* SourceUnit, QueryPredicates::FCorpseFilterRef Predicate) const;
	
	void PushCorpse(AUnit* Unit, FTacCoordinates Coords);
	AUnit* GetTopCorpse(FTacCoordinates Coords) const;
	AUnit* PopCorpse(FTacCoordinates Coords);
	int32 CorpsesNum(FTacCoordinates Coords) const;
	const TArray<TObjectPtr<AUnit>>& GetCorpseStack(FTacCoordinates Coords) const;

	TArray<AUnit*> GetUnitsInCells(const TArray<FTacCoordinates>& CellCoords, ETacGridLayer Layer) const;

	// Collects units from the specified storage locations
	TArray<AUnit*> GetUnits(EUnitQuerySource Sources) const;
	// Collects units from the specified storage locations, filtered by Predicate
	TArray<AUnit*> GetUnits(EUnitQuerySource Sources, QueryPredicates::FCellFilterPredicate Predicate) const;

	// Primitive spawn: creates actor, places in grid, assigns team. No event binding, no turn registration.
	AUnit* SpawnUnit(TSubclassOf<AUnit> UnitClass, UUnitDefinition* Definition, FTacCoordinates Cell,
	                 UBattleTeam* Team);
	// Removes unit from grid data and its team. Does NOT destroy or HandleDeath.
	void RemoveUnitFromGrid(AUnit* Unit);

	// Off-field container: alive units removed from grid due to status (Fleeing etc.), team membership preserved.
	// Deduces cleanup flags from unit's current status (Fleeing -> both true, others -> false).
	void PlaceUnitOffField(AUnit* Unit);
	void PlaceUnitOffField(AUnit* Unit, bool bClearEffects, bool bUnsubscribeAbilities);
	// Returns false if cell is invalid or occupied. checkf's that unit is in off-field container.
	bool ReturnUnitToField(const FGuid& UnitID, FTacCoordinates TargetCoords);
	bool IsUnitOffField(const AUnit* Unit) const;
	TArray<AUnit*> GetOffFieldUnits() const;

	// Marks a unit as despawned-but-not-finalized; stays resolvable via GetUnits(PendingDespawn) until FinalizeDespawn.
	void AddPendingDespawn(AUnit* Unit);
	// Removes the unit from the pending buffer and returns it, for the caller to actually destroy. checkf's presence - broken contract otherwise.
	AUnit* FinalizeDespawn(FGuid UnitId);

private:
#if WITH_EDITOR
	friend class UTacGridEditorInitializer;
#endif
	TArray<FGridRow>& GetLayer(ETacGridLayer Layer);
	const TArray<FGridRow>& GetLayer(ETacGridLayer Layer) const;

	UPROPERTY()
	TArray<FGridRow> GroundLayer;
	UPROPERTY()
	TArray<FGridRow> AirLayer;
	UPROPERTY()
	TMap<FGuid, TObjectPtr<AUnit>> OffFieldUnits;
	UPROPERTY()
	TMap<FGuid, TObjectPtr<AUnit>> PendingDespawnUnits;
	UPROPERTY()
	TObjectPtr<ATacBattleGrid> Grid;
	UPROPERTY()
	TObjectPtr<UBattleTeam> AttackerTeam;
	UPROPERTY()
	TObjectPtr<UBattleTeam> DefenderTeam;
	bool bPlayerIsAttacker = false;
	FVector GridWorldLocation;
};
