#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameMechanics/Units/Stats/UnitStats.h"
#include "GameMechanics/Units/Components/UnitComponentEntry.h"
#include "GameMechanics/Units/Components/Config/UnitVisualDefinition.h"
#include "GameMechanics/Units/Combat/WeaponDataAsset.h"
#include "UnitDefinition.generated.h"

class UUnitAbilityDefinition;

UCLASS(BlueprintType)
class KBS_API UUnitDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId("UnitDefinition", GetFName()); }
	// Culture-independent name for logs: the asset's name
	FString GetLogName() const { return GetName(); }
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UUnitVisualDefinition> VisualDefinition;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText UnitName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity", meta = (MultiLine = true))
	FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stats")
	FUnitCoreStats BaseStatsTemplate;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
	TArray<FWeaponData> DefaultWeapons;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Abilities|DefaultSlots", meta = (DisplayName = "Attack"))
	TObjectPtr<UUnitAbilityDefinition> DefaultAttackAbility;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Abilities|DefaultSlots", meta = (DisplayName = "Move"))
	TObjectPtr<UUnitAbilityDefinition> DefaultMoveAbility;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Abilities|DefaultSlots", meta = (DisplayName = "Wait"))
	TObjectPtr<UUnitAbilityDefinition> DefaultWaitAbility;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Abilities|DefaultSlots", meta = (DisplayName = "Defend"))
	TObjectPtr<UUnitAbilityDefinition> DefaultDefendAbility;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Abilities|DefaultSlots", meta = (DisplayName = "Flee"))
	TObjectPtr<UUnitAbilityDefinition> DefaultFleeAbility;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Abilities")
	TArray<TObjectPtr<UUnitAbilityDefinition>> AdditionalAbilities;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Abilities|Spellbook")
	TArray<TObjectPtr<UUnitAbilityDefinition>> SpellbookAbilities;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement")
	float MovementSpeed = 300.0f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid")
	int32 UnitSize = 1; // 1 = single cell, 2 = two cells
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid")
	int32 FlankArrivalDelay = 3; // turns unit cannot act after getting onto the flank, except a push from the entrance to the rear; 0 = no delay
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grid")
	int32 FlankAdvanceDelay = 3; // turns unit cannot act after pushing from the flank entrance to the rear; 0 = no delay
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Components")
	TArray<FUnitComponentEntry> ComponentEntries;
};
