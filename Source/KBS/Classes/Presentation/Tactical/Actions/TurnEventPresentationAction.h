#pragma once
#include "CoreMinimal.h"
#include "GameplayTypes/LogTypesLibrary.h"
#include "GameplayTypes/TeamConstants.h"
#include "Presentation/Core/PresentationSequenceAction.h"
#include "TurnEventPresentationAction.generated.h"

class UTacTurnPresentationSubsystem;

USTRUCT(BlueprintType)
struct FTurnEventActionContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	TObjectPtr<UTacTurnPresentationSubsystem> Announcer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	ETurnChangeKind Kind = ETurnChangeKind::Turn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	ETeamSide TeamSide = ETeamSide::Attacker;
};

// Announces a round/turn change to presentation listeners in sequence order; silent in Instant playback.
UCLASS(BlueprintType, Blueprintable)
class KBS_API UTurnEventPresentationAction : public UPresentationSequenceAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FTurnEventActionContext Context;

protected:
	virtual void OnExecute(EPlaybackMode PlaybackMode) override;
	virtual void OnCleanup() override;
};
