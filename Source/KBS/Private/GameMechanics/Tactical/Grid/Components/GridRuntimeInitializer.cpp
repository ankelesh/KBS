#include "GameMechanics/Tactical/Grid/Components/GridRuntimeInitializer.h"
#include "GameMechanics/Tactical/Grid/TacBattleGrid.h"
#include "GameMechanics/Tactical/Grid/Components/GridDataManager.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacLogSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogPayloads.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "GameplayTypes/GridCoordinates.h"

UGridRuntimeInitializer::UGridRuntimeInitializer()
{
	PrimaryComponentTick.bCanEverTick = false;
}

ATacBattleGrid* UGridRuntimeInitializer::GetGrid() const
{
	return Cast<ATacBattleGrid>(GetOwner());
}

void UGridRuntimeInitializer::SpawnFromBattleSetup(const FTacticalBattleSetup& Setup, TSubclassOf<AUnit> DefaultUnitClass)
{
	ATacBattleGrid* Grid = GetGrid();
	checkf(Grid, TEXT("GridRuntimeInitializer: owner is not a battle grid"));
	checkf(DefaultUnitClass, TEXT("GridRuntimeInitializer: DefaultUnitClass is not set on grid"));

	SpawnTeamUnits(Setup.AttackerUnits, ETeamSide::Attacker, DefaultUnitClass);
	SpawnTeamUnits(Setup.DefenderUnits, ETeamSide::Defender, DefaultUnitClass);
}

void UGridRuntimeInitializer::SpawnTeamUnits(const TArray<FBattleUnitPlacement>& Units, ETeamSide Side,
                                              TSubclassOf<AUnit> UnitClass)
{
	ATacBattleGrid* Grid = GetGrid();
	UGridDataManager* DM = Grid->GetDataManager();
	checkf(DM, TEXT("GridRuntimeInitializer: DataManager is null"));

	UTacLogSubsystem* LogSubsystem = GetWorld()->GetSubsystem<UTacLogSubsystem>();
	checkf(LogSubsystem, TEXT("GridRuntimeInitializer: TacLogSubsystem missing"));

	UBattleTeam* Team = DM->GetTeamBySide(Side);

	for (const FBattleUnitPlacement& Placement : Units)
	{
		checkf(Placement.Definition, TEXT("GridRuntimeInitializer: placement without a unit definition"));
		const FTacCoordinates Coords = Placement.ToGridCoordinates(Side);

		AUnit* NewUnit = DM->SpawnUnit(UnitClass, Placement.Definition, Coords, Team);
		if (!NewUnit)
		{
			UE_LOG(LogTemp, Error, TEXT("GridRuntimeInitializer: Failed to spawn %s at [%d,%d]"),
				*Placement.Definition->UnitName.ToString(), Coords.Row, Coords.Col);
			continue;
		}

		// Unit is spawned and placed atomically by SpawnUnit, so the event opens and closes here
		LogSubsystem->RegisterUnit(NewUnit->GetUnitID(), Placement.Definition->UnitName.ToString());
		const FGuid SpawnEventId = LogSubsystem->OpenEvent(ETacLogEventType::UnitSpawn,
			ETacLogEventOrigin::Initiated, NewUnit->GetUnitID(), FGuid());

		FUnitSpawnPayload Payload;
		Payload.SpawnedUnitId    = NewUnit->GetUnitID();
		Payload.SpawnCoords      = Coords;
		Payload.TeamSide         = Team->GetTeamSide();
		Payload.bIsSummon        = false;
		Payload.UnitDefinitionId = Placement.Definition->GetPrimaryAssetId();
		LogSubsystem->CloseEvent(SpawnEventId,
			TInstancedStruct<FTacLogPayload>::Make<FUnitSpawnPayload>(MoveTemp(Payload)));
	}
}
