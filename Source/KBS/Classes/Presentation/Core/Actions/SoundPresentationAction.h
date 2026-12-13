#pragma once
#include "CoreMinimal.h"
#include "Presentation/Core/PresentationSequenceAction.h"
#include "SoundPresentationAction.generated.h"

class USoundBase;

USTRUCT(BlueprintType)
struct FSoundActionContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> Sound;

	// The sound plays at its location at execution time.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<AActor> Actor;
};

// Fire-and-forget world sound; silent in Instant playback.
UCLASS(BlueprintType, Blueprintable)
class KBS_API USoundPresentationAction : public UPresentationSequenceAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	FSoundActionContext Context;

protected:
	virtual void OnExecute(EPlaybackMode PlaybackMode) override;
	virtual void OnCleanup() override;
};
