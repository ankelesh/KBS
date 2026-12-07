#include "GameMechanics/Tactical/Grid/Editor/TacGridEditorInitializer.h"

#if WITH_EDITOR

#include "GameMechanics/Tactical/Grid/TacBattleGrid.h"
#include "GameMechanics/Tactical/Grid/Components/GridDataManager.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacLogSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Logs/TacLogPayloads.h"
#include "GameplayTypes/GridCoordinates.h"

UTacGridEditorInitializer::UTacGridEditorInitializer()
{
	PrimaryComponentTick.bCanEverTick = false;
}

ATacBattleGrid* UTacGridEditorInitializer::GetGrid() const
{
	return Cast<ATacBattleGrid>(GetOwner());
}

void UTacGridEditorInitializer::SpawnAndPlaceUnits()
{
	ATacBattleGrid* Grid = GetGrid();
	if (!Grid || !Grid->GetDataManager())
	{
		return;
	}

	UTacLogSubsystem* LogSubsystem = GetWorld()
		? GetWorld()->GetSubsystem<UTacLogSubsystem>()
		: nullptr;

	for (const FUnitPlacement& Placement : Grid->GetEditorUnitPlacements())
	{
		if (!Placement.UnitClass)
		{
			continue;
		}
		if (!FTacCoordinates::IsValidCell(Placement.Row, Placement.Col))
		{
			UE_LOG(LogTemp, Warning, TEXT("Invalid cell [%d,%d] for unit placement"), Placement.Row, Placement.Col);
			continue;
		}
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = Grid;
		AUnit* NewUnit = GetWorld()->SpawnActorDeferred<AUnit>(Placement.UnitClass, FTransform::Identity, Grid, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (NewUnit)
		{
			if (Placement.Definition)
			{
				NewUnit->SetUnitDefinition(Placement.Definition);
			}
			NewUnit->FinishSpawning(FTransform::Identity);
			UBattleTeam* Team = Placement.bIsAttacker ? Grid->GetDataManager()->GetAttackerTeam() : Grid->GetDataManager()->GetDefenderTeam();
			Team->AddUnit(NewUnit);
			NewUnit->SetTeamSide(Team->GetTeamSide());

			FGuid SpawnEventId;
			if (LogSubsystem)
			{
				FString TypeName = Placement.Definition ? Placement.Definition->UnitName.ToString() : TEXT("Unit");
				LogSubsystem->RegisterUnit(NewUnit->GetUnitID(), TypeName);
				SpawnEventId = LogSubsystem->OpenEvent(ETacLogEventType::UnitSpawn,
					ETacLogEventOrigin::Initiated, NewUnit->GetUnitID(), FGuid());
			}

			const bool bPlaced = Grid->GetDataManager()->PlaceUnit(NewUnit, Placement.Row, Placement.Col, Placement.Layer);
			if (bPlaced)
			{
				UE_LOG(LogTemp, Log, TEXT("Placed unit at [%d,%d] on layer %d"), Placement.Row, Placement.Col, (int32)Placement.Layer);
				if (LogSubsystem && SpawnEventId.IsValid())
				{
					FUnitSpawnPayload Payload;
					Payload.SpawnedUnitId = NewUnit->GetUnitID();
					Payload.SpawnCoords   = FTacCoordinates(Placement.Row, Placement.Col, Placement.Layer);
					Payload.TeamSide      = Team->GetTeamSide();
					Payload.bIsSummon     = false;
					if (Placement.Definition)
						Payload.UnitDefinitionId = Placement.Definition->GetPrimaryAssetId();
					LogSubsystem->CloseEvent(SpawnEventId,
						TInstancedStruct<FTacLogPayload>::Make<FUnitSpawnPayload>(MoveTemp(Payload)));
				}
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("Failed to place unit at [%d,%d]"), Placement.Row, Placement.Col);
				if (LogSubsystem && SpawnEventId.IsValid())
				{
					FUnitSpawnPayload Payload;
					Payload.SpawnedUnitId = NewUnit->GetUnitID();
					Payload.SpawnCoords   = FTacCoordinates(Placement.Row, Placement.Col, Placement.Layer);
					Payload.TeamSide      = Team->GetTeamSide();
					Payload.bIsSummon     = false;
					LogSubsystem->CloseEvent(SpawnEventId,
						TInstancedStruct<FTacLogPayload>::Make<FUnitSpawnPayload>(MoveTemp(Payload)));
				}
				Team->RemoveUnit(NewUnit);
				NewUnit->Destroy();
			}
		}
	}
}

#endif // WITH_EDITOR
