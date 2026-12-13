#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"

DEFINE_LOG_CATEGORY(LogTacGrid);
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacGridMovementService.h"
#include "GameMechanics/Tactical/Grid/Subsystems/Services/TacGridTargetingService.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "GameMechanics/Units/Abilities/AbilityInventoryComponent.h"
#include "GameMechanics/Tactical/Grid/Components/GridDataManager.h"
#include "GameMechanics/Tactical/Grid/TacBattleGrid.h"
#include "GameMechanics/Tactical/Grid/Components/GridHighlightComponent.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacSubsystemControl.h"
#include "GameMechanics/Units/Components/UnitVisualsComponent.h"
#include "Presentation/Tactical/TacticalPresentationBuilderConfig.h"

void UTacGridSubsystem::RegisterManager(UGridDataManager* InDataManager)
{
	if (!InDataManager)
	{
		UE_LOG(LogTacGrid, Error, TEXT("TacGridSubsystem: Cannot register null DataManager"));
		return;
	}

	ATacBattleGrid* Grid = InDataManager->GetGrid();
	if (!Grid)
	{
		UE_LOG(LogTacGrid, Error, TEXT("TacGridSubsystem: DataManager has no Grid reference"));
		return;
	}

	UGridHighlightComponent* Highlight = Grid->GetHighlightComponent();
	if (!Highlight)
	{
		UE_LOG(LogTacGrid, Error, TEXT("TacGridSubsystem: Grid has no HighlightComponent"));
		return;
	}

	DataManager = InDataManager;
	HighlightComponent = Highlight;

	for (AUnit* Unit : DataManager->GetUnits(EUnitQuerySource::OnField))
	{
		Unit->OnUnitDied.AddDynamic(this, &UTacGridSubsystem::HandleUnitDied);
	}

	GridMovementService = NewObject<UTacGridMovementService>(this);
	GridMovementService->Initialize(InDataManager);
	GridTargetingService = NewObject<UTacGridTargetingService>(this);
	GridTargetingService->Initialize(InDataManager);
	for (AUnit* Unit : DataManager->GetUnits(EUnitQuerySource::OnField | EUnitQuerySource::OffField))
	{
		Unit->GetAbilityInventory()->EnsureValidAbility();
	}
	UE_LOG(LogTacGrid, Log, TEXT("RegisterManager: grid '%s' ready"), *Grid->GetName());
	UTacSubsystemControl* Control = GetWorld()->GetSubsystem<UTacSubsystemControl>();
	checkf(Control, TEXT("TacGridSubsystem: TacSubsystemControl is nullptr"));
	Control->NotifyGridReady();
}

TArray<AUnit*> UTacGridSubsystem::GetActiveUnits()
{
	if (!DataManager) return TArray<AUnit*>();
	return DataManager->GetUnits(EUnitQuerySource::OnField);
}

TArray<AUnit*> UTacGridSubsystem::GetAllAliveUnits()
{
	if (!DataManager) return TArray<AUnit*>();
	return DataManager->GetUnits(EUnitQuerySource::OnField | EUnitQuerySource::OffField);
}

TArray<AUnit*> UTacGridSubsystem::GetAllUnits()
{
	if (!DataManager) return TArray<AUnit*>();
	return DataManager->GetUnits(EUnitQuerySource::OnField | EUnitQuerySource::OffField
		| EUnitQuerySource::Corpses | EUnitQuerySource::PendingDespawn);
}

TArray<AUnit*> UTacGridSubsystem::GetDeadUnits()
{
	if (!DataManager) return TArray<AUnit*>();
	return DataManager->GetUnits(EUnitQuerySource::Corpses);
}

UBattleTeam* UTacGridSubsystem::GetAttackerTeam()
{
	
	return DataManager->GetAttackerTeam();
}

UBattleTeam* UTacGridSubsystem::GetDefenderTeam()
{
	
	return DataManager->GetDefenderTeam();
}

UBattleTeam* UTacGridSubsystem::GetPlayerTeam()
{
	return DataManager->GetPlayerTeam();
}

bool UTacGridSubsystem::IsBothTeamsAnyUnitAlive()
{
	if (!DataManager) return false;
	return DataManager->GetAttackerTeam()->CanContinueFight() && DataManager->GetDefenderTeam()->CanContinueFight();
}

UBattleTeam* UTacGridSubsystem::GetWinnerTeam()
{
	UBattleTeam* AttackerTeam = DataManager->GetAttackerTeam();
	UBattleTeam* DefenderTeam = DataManager->GetDefenderTeam();

	if (!AttackerTeam || !DefenderTeam) return nullptr;

	bool bAttackerAlive = AttackerTeam->CanContinueFight();
	bool bDefenderAlive = DefenderTeam->CanContinueFight();

	if (bAttackerAlive && !bDefenderAlive)
	{
		return AttackerTeam;
	}
	if (bDefenderAlive && !bAttackerAlive)
	{
		return DefenderTeam;
	}

	return nullptr;
}

void UTacGridSubsystem::ShowHighlights(const TArray<FTacCoordinates>& Cells, EHighlightType HighlightType)
{
	HighlightComponent->ShowHighlights(Cells, HighlightType);
}

void UTacGridSubsystem::ClearHighlights(EHighlightType HighlightType)
{
	HighlightComponent->ClearHighlights(HighlightType);
}

void UTacGridSubsystem::ClearAllHighlights()
{
	HighlightComponent->ClearAllHighlights();
}

bool UTacGridSubsystem::GetUnitCoordinates(const AUnit* Unit, FTacCoordinates& OutCoordinates) const
{
	if (!DataManager || !Unit)
	{
		return false;
	}

	if (!Unit->GetGridMetadata().IsOnField())
	{
		return false;
	}
	OutCoordinates = Unit->GetGridMetadata().Coords;
	return true;
}

TArray<AUnit*> UTacGridSubsystem::GetOffFieldUnits() const
{
	if (!DataManager) return TArray<AUnit*>();
	return DataManager->GetOffFieldUnits();
}

bool UTacGridSubsystem::IsUnitOffField(const AUnit* Unit) const
{
	if (!DataManager) return false;
	return DataManager->IsUnitOffField(Unit);
}

void UTacGridSubsystem::PlaceUnitOffField(AUnit* Unit)
{
	DataManager->PlaceUnitOffField(Unit);
}

UTacticalPresentationBuilderConfig* UTacGridSubsystem::GetPresentationConfig() const
{
	const ATacBattleGrid* Grid = DataManager ? DataManager->GetGrid() : nullptr;
	return Grid ? Grid->GetConfig()->PresentationConfig : nullptr;
}

UAudioSceneDefinition* UTacGridSubsystem::GetAudioScene() const
{
	const ATacBattleGrid* Grid = DataManager ? DataManager->GetGrid() : nullptr;
	return Grid ? Grid->GetConfig()->AudioScene : nullptr;
}

void UTacGridSubsystem::DespawnUnit(AUnit* Unit)
{
	checkf(Unit, TEXT("DespawnUnit: Unit must not be null"));
	const FTacCoordinates Coords = Unit->GetGridMetadata().Coords;
	const bool bWasOnField = Unit->GetGridMetadata().IsOnField();

	Unit->HandleDeath();

	// HandleUnitDied (bound to OnUnitDied) already pushed a corpse via the generic death path -
	// despawns aren't combat deaths, so undo that; nothing should appear on the field.
	if (bWasOnField)
	{
		DataManager->PopCorpse(Coords);
	}

	// Stays resolvable (UnitLookup, EUnitQuerySource::PendingDespawn) until presentation finalizes it.
	DataManager->AddPendingDespawn(Unit);
}

void UTacGridSubsystem::FinalizeDespawnedUnit(AUnit* Unit)
{
	checkf(Unit, TEXT("FinalizeDespawnedUnit: Unit must not be null"));
	AUnit* Despawned = DataManager->FinalizeDespawn(Unit->GetUnitID());
	DataManager->RemoveUnitFromGrid(Despawned);

	// Actual actor destruction is deferred pending investigation of turn-order/ability-event-subsystem
	// cleanup - for now, finalize just takes the actor out of sight and out of cursor traces.
	Despawned->SetActorHiddenInGame(true);
	Despawned->SetActorEnableCollision(false);
}

bool UTacGridSubsystem::IsCorpse(const AUnit* Unit) const
{
	checkf(Unit, TEXT("IsCorpse: Unit must not be null"));
	return DataManager->GetCorpseStack(Unit->GetGridMetadata().Coords).Contains(Unit);
}

void UTacGridSubsystem::HandleUnitDied(AUnit* Unit)
{
	if (!Unit->GetGridMetadata().IsOnField())
	{
		return;
	}
	DataManager->PushCorpse(Unit, Unit->GetGridMetadata().Coords);
	DataManager->RemoveUnit(Unit);
}

AUnit* UTacGridSubsystem::SpawnSummonedUnit(TSubclassOf<AUnit> UnitClass, UUnitDefinition* Definition,
                                             FTacCoordinates Cell, UBattleTeam* Team)
{
	AUnit* NewUnit = DataManager->SpawnUnit(UnitClass, Definition, Cell, Team);
	if (!NewUnit) return nullptr;

	NewUnit->OnUnitDied.AddDynamic(this, &UTacGridSubsystem::HandleUnitDied);

	UTacTurnSubsystem* TurnSub = GetWorld()->GetSubsystem<UTacTurnSubsystem>();
	checkf(TurnSub, TEXT("SpawnSummonedUnit: TurnSubsystem missing"));
	TurnSub->RegisterSummonedUnit(NewUnit);

	return NewUnit;
}
