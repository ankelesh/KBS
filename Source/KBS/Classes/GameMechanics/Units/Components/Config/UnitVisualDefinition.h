#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Misc/DataValidation.h"
#include "UnitVisualDefinition.generated.h"

class USkeletalMesh;
class UStaticMesh;
class UMaterialInterface;
class UAnimMontage;
class UKbsSoundSet;

UENUM(BlueprintType)
enum class EUnitMeshType : uint8
{
	Skeletal UMETA(DisplayName = "Skeletal Mesh"),
	Static   UMETA(DisplayName = "Static Mesh")
};

USTRUCT(BlueprintType)
struct FUnitMeshDescriptor
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh")
	EUnitMeshType MeshType = EUnitMeshType::Skeletal;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh", meta = (EditCondition = "MeshType == EUnitMeshType::Skeletal", EditConditionHides))
	TSoftObjectPtr<USkeletalMesh> SkeletalMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mesh", meta = (EditCondition = "MeshType == EUnitMeshType::Static", EditConditionHides))
	TSoftObjectPtr<UStaticMesh> StaticMesh;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	FName ParentSocket = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	FTransform RelativeTransform = FTransform::Identity;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Materials")
	TArray<TSoftObjectPtr<UMaterialInterface>> MaterialOverrides;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	bool bIsPrimaryMesh = false;
	// Shown only while the unit's visual state has all these tags. Empty = always visible. Not allowed on the primary mesh.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visibility")
	FGameplayTagContainer VisibleWhen;
};

UCLASS(BlueprintType)
class KBS_API UUnitAnimationSet : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	// Tag-to-montage map. Lookup falls back to parent tags (e.g. Attack.Slash -> Attack).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TMap<FGameplayTag, TObjectPtr<UAnimMontage>> Montages;
};

class UUnitRigDefinition;

// Places a rig in a unit. Root slots attach to the unit, child slots to a socket of the parent rig's primary mesh.
USTRUCT(BlueprintType)
struct FUnitRigSlot
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rig")
	FName RigId = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rig")
	TObjectPtr<UUnitRigDefinition> Rig;
	// None = attached to the unit
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	FName ParentRigId = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	FName ParentSocket = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attachment")
	FTransform RelativeTransform = FTransform::Identity;
};

// Visual-only data asset for a unit. Can be swapped at runtime for mid-game appearance changes.
// Montages (death, hit reaction, attack) are resolved by tag from each rig's AnimationSet — see UnitVisualTags.h.
UCLASS(BlueprintType)
class KBS_API UUnitVisualDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	// Unit-level sounds; a rig-specific set takes priority when present.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<UKbsSoundSet> Sounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rigs")
	TArray<FUnitRigSlot> Rigs;
	// Gameplay focus: attack montages, muzzle sockets and weapons use this rig
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rigs")
	FName AnchorRigId = NAME_None;
	// Visual state the unit starts with and returns to on SwapVisualDefinition
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rigs")
	FGameplayTagContainer DefaultVisualTags;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Display")
	TObjectPtr<UTexture2D> Portrait;
	// Circle crop of Portrait for medallions, normalized UV space
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Display")
	FVector2D PortraitCenter = FVector2D(0.5, 0.5);
	// Normalized to texture width
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Display", meta = (ClampMin = "0.01", ClampMax = "1"))
	float PortraitRadius = 0.5f;

	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
};
