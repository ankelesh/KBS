#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTypes/TeamConstants.h"
#include "GridConfig.generated.h"

class UMaterialInterface;
class UNiagaraSystem;
class UTacticalPresentationBuilderConfig;
class UAudioSceneDefinition;

UCLASS(BlueprintType)
class KBS_API UGridConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Highlight|Decals")
	TObjectPtr<UMaterialInterface> MovementDecalMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Highlight|Decals")
	TObjectPtr<UMaterialInterface> AttackDecalMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Highlight|Decals")
	TObjectPtr<UMaterialInterface> CurrentSelectedDecalMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Highlight|Decals")
	TObjectPtr<UMaterialInterface> FriendlyDecalMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Teams")
	ETeamSide PlayerTeamSide = ETeamSide::Attacker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Highlight|VFX", meta = (DisplayName = "Niagara Systems (indexed by EHighlightType)"))
	TArray<TObjectPtr<UNiagaraSystem>> HighlightNiagaraSystems;

	// Half-depth of the decal projection box; its top is kept at ground level so it never climbs onto unit models.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Highlight|Decals", meta = (ClampMin = "0.1"))
	float DecalHalfDepth = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cells|Sizes")
	float CellSize = 200.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cells|Sizes")
	float AirLayerHeight = 500.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cells|Sizes")
	float MeshZOffset = 2.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cells|Sizes")
	float GroundCellBoxZExtent = 10.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cells|Sizes")
	float AirCellBoxZExtent = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cells|Materials")
	TObjectPtr<UMaterialInterface> NormalCellMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cells|Materials")
	TObjectPtr<UMaterialInterface> FlankCellMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cells|Materials")
	TObjectPtr<UMaterialInterface> AirCellMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	TObjectPtr<UTacticalPresentationBuilderConfig> PresentationConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UAudioSceneDefinition> AudioScene;
};
