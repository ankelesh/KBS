#include "GameMechanics/Tactical/Grid/TacBattleGrid.h"
#include "GameMechanics/Tactical/Grid/Components/GridDataManager.h"
#include "GameMechanics/Tactical/Grid/Components/GridVisualMeshComponent.h"
#include "GameMechanics/Tactical/Grid/Components/GridHighlightComponent.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameplayTypes/GridCoordinates.h"
#include "KbsGameInstance.h"

#if WITH_EDITOR
#include "GameMechanics/Tactical/Grid/Editor/TacGridEditorInitializer.h"
#include "GameMechanics/Tactical/Grid/Editor/GridEditorVisualComponent.h"
#endif

ATacBattleGrid::ATacBattleGrid()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
	Root->SetMobility(EComponentMobility::Movable);
	VisualMesh = CreateDefaultSubobject<UGridVisualMeshComponent>(TEXT("VisualMesh"));

	DataManager = CreateDefaultSubobject<UGridDataManager>(TEXT("DataManager"));
	HighlightComponent = CreateDefaultSubobject<UGridHighlightComponent>(TEXT("HighlightComponent"));
	RuntimeInitializer = CreateDefaultSubobject<UGridRuntimeInitializer>(TEXT("RuntimeInitializer"));

#if WITH_EDITOR
	EditorInitializer = CreateDefaultSubobject<UTacGridEditorInitializer>(TEXT("EditorInitializer"));
	EditorVisuals = CreateDefaultSubobject<UGridEditorVisualComponent>(TEXT("EditorVisuals"));
#endif
}
void ATacBattleGrid::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
#if WITH_EDITOR
	if (!bShowPreviewGizmos || !GetWorld() || GetWorld()->WorldType != EWorldType::Editor)
	{
		return;
	}
	FlushPersistentDebugLines(GetWorld());
	if (EditorVisuals)
	{
		EditorVisuals->DrawPreview();
	}
#endif
}
void ATacBattleGrid::BeginPlay()
{
	Super::BeginPlay();
	checkf(Config, TEXT("TacBattleGrid: Config is not set on %s"), *GetName());
	// The player side must be settled before InitializeComponents: DataManager caches it.
	const UKbsGameInstance* GI = GetGameInstance<UKbsGameInstance>();
	const bool bHasPendingBattle = GI && GI->HasPendingBattle();
	PlayerTeamSide = bHasPendingBattle ? GI->GetPendingBattle().GetPlayerTeamSide() : Config->PlayerTeamSide;
	InitializeComponents();
	
	// Register with TacGridSubsystem
	UWorld* World = GetWorld();
	checkf(World, TEXT("TacBattleGrid: World is null in BeginPlay"));

	UTacGridSubsystem* GridSubsystem = World->GetSubsystem<UTacGridSubsystem>();
	checkf(GridSubsystem, TEXT("TacBattleGrid: Failed to get TacGridSubsystem"));

	if (bHasPendingBattle)
	{
		RuntimeInitializer->SpawnFromBattleSetup(GI->GetPendingBattle(), DefaultUnitClass);
	}
#if WITH_EDITOR
	else if (EditorInitializer)
	{
		EditorInitializer->SpawnAndPlaceUnits();
	}
#endif

	// RegisterManager triggers the global init sequence - units must be on grid first
	GridSubsystem->RegisterManager(DataManager);
	UE_LOG(LogTemp, Log, TEXT("TacBattleGrid: Registered with TacGridSubsystem"));

}
void ATacBattleGrid::InitializeComponents()
{
	DataManager->Initialize(this);
	HighlightComponent->Initialize(Root, Config);
	HighlightComponent->CreateHighlightPool();
	VisualMesh->Initialize(this);
}

bool ATacBattleGrid::FindCellByComponent(const UPrimitiveComponent* Component, FTacCoordinates& OutCell) const
{
	return VisualMesh->FindCellByBox(Component, OutCell);
}
