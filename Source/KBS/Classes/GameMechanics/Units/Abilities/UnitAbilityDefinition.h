#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTags.h"
#include "Misc/DataValidation.h"
#include "GameplayTypes/DamageTypes.h"
#include "GameplayTypes/AbilityTypes.h"
#include "UnitAbilityDefinition.generated.h"

class UBattleEffect;
class UUnitAbility;
class UAbilityPresentationAsset;

USTRUCT(BlueprintType)
struct FAbilityConditionalTag
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tag")
	bool bIsPersistent = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tag")
	FGameplayTag ConditionalTag;

	bool IsValid() const { return ConditionalTag.IsValid(); }
};

UCLASS(BlueprintType)
class KBS_API UUnitAbilityDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	FPrimaryAssetId GetPrimaryAssetId() const override { return FPrimaryAssetId("AbilityDefinition", GetFName()); }
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	TSubclassOf<UUnitAbility> AbilityClass;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FText AbilityName;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	TObjectPtr<UTexture2D> Icon;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	int32 MaxUses = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	EAbilityUsesRefresh UsesRefresh = EAbilityUsesRefresh::PerTurn;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	ETargetReach Targeting = ETargetReach::AnyEnemy;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	TArray<TSubclassOf<UBattleEffect>> BattleEffects;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	bool bIsPassive = false;
	// Allows use while the owner is flank-delayed; the ability stays usable off the flank too
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	bool bUsableWhileFlanking = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	EAbilityTurnReleasePolicy DefaultReleasePolicy = EAbilityTurnReleasePolicy::Released;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FAbilityConditionalTag CompletionTag;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability")
	FAbilityConditionalTag LookupTag;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ability|Tags")
	FGameplayTagContainer ExtraTags;

	// Optional visual manifest. Absent = legal, but combat-capable abilities should assign one.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Presentation")
	TObjectPtr<UAbilityPresentationAsset> Presentation;

	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
};
