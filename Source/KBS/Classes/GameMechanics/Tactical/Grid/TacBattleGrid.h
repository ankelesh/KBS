#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "BattleTeam.h"
#include "GridConfig.h"
#include "GameplayTypes/GridCoordinates.h"
#include "Editor/TacGridEditorInitializer.h"
#include "Components/GridRuntimeInitializer.h"
#include "TacBattleGrid.generated.h"

class UGridDataManager;
class UGridHighlightComponent;
class UGridVisualMeshComponent;

#if WITH_EDITOR
class UTacGridEditorInitializer;
class UGridEditorVisualComponent;
#endif

UCLASS()
class KBS_API ATacBattleGrid : public AActor
{
	GENERATED_BODY()
public:
	ATacBattleGrid();
	// Which cell a picked collision box stands for.
	bool FindCellByComponent(const UPrimitiveComponent* Component, FTacCoordinates& OutCell) const;

	// Component exposure
	UGridDataManager* GetDataManager() { return DataManager; }
	UGridHighlightComponent* GetHighlightComponent() { return HighlightComponent; }
	UGridConfig* GetConfig() const { return Config; }
	float GetCellSize() const { return Config->CellSize; }
	float GetAirLayerHeight() const { return Config->AirLayerHeight; }
	float GetMeshZOffset() const { return Config->MeshZOffset; }
	float GetGroundCellBoxZExtent() const { return Config->GroundCellBoxZExtent; }
	float GetAirCellBoxZExtent() const { return Config->AirCellBoxZExtent; }
	ETeamSide GetPlayerTeamSide() const { return PlayerTeamSide; }
	const TArray<FUnitPlacement>& GetEditorUnitPlacements() const { return EditorUnitPlacements; }

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;
private:
	void InitializeComponents();

	UPROPERTY(EditAnywhere, Category = "BattleGrid")
	TObjectPtr<UGridConfig> Config;
	UPROPERTY(EditAnywhere, Category = "BattleGrid|Editor Setup")
	TArray<FUnitPlacement> EditorUnitPlacements;
	UPROPERTY(EditAnywhere, Category = "BattleGrid|ShowPreview")
	bool bShowPreviewGizmos = true;

	// Visuals
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, Category = "BattleGrid|Components")
	TObjectPtr<UGridVisualMeshComponent> VisualMesh;
	UPROPERTY(VisibleAnywhere, Category = "BattleGrid|Components")
	TObjectPtr<UGridHighlightComponent> HighlightComponent;

	// Storage
	UPROPERTY(VisibleAnywhere, Category = "BattleGrid|Components")
	TObjectPtr<UGridDataManager> DataManager;
	// Resolved in BeginPlay from the pending battle, else from Config.
	UPROPERTY(Transient, VisibleInstanceOnly, Category = "BattleGrid|Teams")
	ETeamSide PlayerTeamSide = ETeamSide::Attacker;

	// Logic
	UPROPERTY(VisibleAnywhere, Category = "BattleGrid|Components")
	TObjectPtr<UGridRuntimeInitializer> RuntimeInitializer;

	// BP_Unit class used when spawning from runtime battle setup (always the same BP wrapper)
	UPROPERTY(EditDefaultsOnly, Category = "BattleGrid|Runtime")
	TSubclassOf<AUnit> DefaultUnitClass;


#if WITH_EDITORONLY_DATA
	UPROPERTY(VisibleAnywhere, Category = "BattleGrid|Editor")
	TObjectPtr<UTacGridEditorInitializer> EditorInitializer;
	UPROPERTY(VisibleAnywhere, Category = "BattleGrid|Editor")
	TObjectPtr<UGridEditorVisualComponent> EditorVisuals;
#endif
};