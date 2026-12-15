#pragma once

#include "CoreMinimal.h"
#include "GameplayTypes/TeamConstants.h"
#include "Subsystems/WorldSubsystem.h"
#include "TacAudioDirectorSubsystem.generated.h"

class UBattleTeam;
class UTacTurnPresentationSubsystem;
class UTacGridSubsystem;
class UTacTurnSubsystem;

UCLASS()
class KBS_API UTacAudioDirectorSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

private:
	UFUNCTION()
	void HandleRoundPresented();
	UFUNCTION()
	void HandleTurnPresented(ETeamSide TeamSide);
	UFUNCTION()
	void HandleBattleEnd(UBattleTeam* WinnerTeam);
	void HandleTargetRejected();

	UPROPERTY()
	TObjectPtr<UTacTurnPresentationSubsystem> TurnPresentation;
	UPROPERTY()
	TObjectPtr<UTacGridSubsystem> GridSubsystem;
	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem;
	bool bBattleSceneStarted = false;
};
