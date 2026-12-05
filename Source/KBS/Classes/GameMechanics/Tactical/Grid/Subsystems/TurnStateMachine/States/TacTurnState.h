#pragma once
#include "CoreMinimal.h"
#include "GameplayTypes/GridCoordinates.h"
#include "TacTurnState.generated.h"

class FTacTurnOrder;

UENUM(BlueprintType)
enum class ETurnState : uint8
{
	// Battle loop
	EBattleInitializationState,
	// Main loop
	ERoundStartState,
	ETurnStartState,
	EActionsProcessingState,
	ETurnEndState,
	ERoundEndState,
	EBattleEndState
};

UENUM(BlueprintType)
enum class ETurnProcessingSubstate : uint8
{
	EFreeState, // can release state
	EAwaitingPresentationState, // can release, but needs presentation to end
	EAwaitingInputState, // can not proceed until input
	EProcessingEndState
};
class AUnit;
class UUnitAbility;
class UTacTurnSubsystem;
class FTacTurnOrder;
class UTacAICombatService;
class FTacTurnState
{
public:
	friend class UTacTurnSubsystem;
	virtual ~FTacTurnState() = default;
	explicit FTacTurnState(UTacTurnSubsystem* Parent, ETurnProcessingSubstate Substate = ETurnProcessingSubstate::EFreeState)
		: TurnProcessing(Substate), ParentTurnSubsystem(Parent) {}
	virtual void Enter();
	virtual void Exit();
	virtual void CellClicked(FTacCoordinates Cell) {}
	virtual void AbilityClicked(UUnitAbility * Ability) {}
	virtual void OnPresentationComplete() {}
	void SetParentTurnSubsystem(UTacTurnSubsystem * Parent) { ParentTurnSubsystem = Parent; };
	virtual ETurnProcessingSubstate CanReleaseState(){ return TurnProcessing; };
	// Cells the player is currently being asked to choose from.
	virtual TArray<FTacCoordinates> GetSelectableCells() const { return {}; }
	virtual ETurnState NextState() = 0;
protected:
	FTacTurnOrder* GetTurnOrder();
	void ReloadTurnOrder();
	void IncrementRound();
	void BroadcastRoundStart();
	void BroadcastRoundEnd();
	void BroadcastTurnEnd();
	void BroadcastTurnStart();
	void BroadcastBattleStart();
	void BroadcastBattleEnd();
	UTacAICombatService* GetAIService();
	bool CheckWinCondition() const;
	ETurnProcessingSubstate TurnProcessing = ETurnProcessingSubstate::EFreeState;
	UTacTurnSubsystem* ParentTurnSubsystem;
};
