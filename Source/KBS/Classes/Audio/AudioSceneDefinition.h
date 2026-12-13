#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "AudioSceneDefinition.generated.h"

class USoundBase;

// Music and ambience of one place; either may be empty.
UCLASS(BlueprintType)
class KBS_API UAudioSceneDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> Music;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio")
	TObjectPtr<USoundBase> Ambience;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0.0"))
	float FadeSeconds = 1.f;
};
