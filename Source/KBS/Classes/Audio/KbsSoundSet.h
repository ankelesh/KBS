#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "KbsSoundSet.generated.h"

class USoundBase;

USTRUCT()
struct FKbsSoundMap
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Audio", meta = (Categories = "Audio"))
	TMap<FGameplayTag, TObjectPtr<USoundBase>> Sounds;
};

// Sounds shared by a body type or a weapon family.
UCLASS(BlueprintType)
class KBS_API UKbsSoundSegment : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (Categories = "Audio"))
	TMap<FGameplayTag, TObjectPtr<USoundBase>> Sounds;
};

// Own sounds first, then the segments in order; the first key wins.
UCLASS(BlueprintType)
class KBS_API UKbsSoundSet : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (Categories = "Audio"))
	TMap<FGameplayTag, TObjectPtr<USoundBase>> Sounds;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TArray<TObjectPtr<UKbsSoundSegment>> Segments;
};

namespace KbsAudio
{
	KBS_API FKbsSoundMap Merge(const UKbsSoundSet& Set);

	// The only place the lookup rule lives: the exact tag across the whole chain, then one element shorter.
	KBS_API USoundBase* Resolve(TConstArrayView<const FKbsSoundMap*> Chain, FGameplayTag Tag);
}
