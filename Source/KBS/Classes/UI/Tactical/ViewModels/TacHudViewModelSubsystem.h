#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TacHudViewModelSubsystem.generated.h"

class UBattleViewModel;
class UTacTurnSubsystem;

// Owns the tactical HUD ViewModels and feeds them from gameplay events
UCLASS()
class KBS_API UTacHudViewModelSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UBattleViewModel* GetBattle() const { return Battle; }

private:
	UFUNCTION()
	void HandleRoundStart(int32 Round);

	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem;

	UPROPERTY()
	TObjectPtr<UBattleViewModel> Battle;
};
