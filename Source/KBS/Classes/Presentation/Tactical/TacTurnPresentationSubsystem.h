#pragma once

#include "CoreMinimal.h"
#include "GameplayTypes/TeamConstants.h"
#include "Subsystems/WorldSubsystem.h"
#include "TacTurnPresentationSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRoundPresented);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTurnPresented, ETeamSide, TeamSide);

// Announces round and turn changes at their place in the presentation order; broadcast by UTurnEventPresentationAction.
UCLASS()
class KBS_API UTacTurnPresentationSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Presentation")
	FOnRoundPresented OnRoundPresented;

	UPROPERTY(BlueprintAssignable, Category = "Presentation")
	FOnTurnPresented OnTurnPresented;
};
