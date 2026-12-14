// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TurnStateMachine/TacTurnOrder.h"
#include "TurnStateMachine/States/TacTurnState.h"
#include "TacCategoryLogger.h"
#include "TacTurnSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogKBSTurn, Log, All);

class UTacGridSubsystem;
class UTacAICombatService;
class UBattleTeam;
class UTacticalPresentationBuilder;
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoundStart, int32, Turn);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoundEnd, int32, Turn);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTurnStart, AUnit*, Unit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTurnEnd, AUnit*, Unit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBattleEnd, UBattleTeam*, WinnerTeam);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBattleStart);
class FTacTurnState;
class AUnit;
class UUnitAbility;
struct FTacCoordinates;

UCLASS()
class KBS_API UTacTurnSubsystem : public UWorldSubsystem
{
public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	GENERATED_BODY()

public:
	friend class FTacTurnState;

	// Subsystem lifecycle
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// Delegates
	FOnRoundStart OnRoundStart;
	FOnRoundEnd OnRoundEnd;
	FOnTurnStart OnTurnStart;
	FOnTurnEnd OnTurnEnd;
	// Fires once when battle initialization finishes, before round 1 starts.
	FOnBattleStart OnBattleStart;
	FOnBattleEnd OnBattleEnd;
	// Queue changed outside a turn start: wait, death, summon, round repopulation
	FSimpleMulticastDelegate OnTurnOrderChanged;
	// The player's chosen target was refused; input is still awaited
	FSimpleMulticastDelegate OnTargetRejected;

	// Battle control
	void StartBattle();

	// Turn order operations
	void Wait();
	void RegisterSummonedUnit(AUnit* Unit);

	// Input forwarding
	void CellClicked(FTacCoordinates Cell);
	void AbilityClicked(UUnitAbility* Ability);

	int32 GetCurrentRound() const { return CurrentRound; }
	bool HasBattleStarted() const { return bBattleStarted; }
	bool IsBattleOver() const { return CurrentStateEnum == ETurnState::EBattleEndState; }
	// Cells the player may currently target; empty when no input is awaited.
	TArray<FTacCoordinates> GetSelectableCells() const;
	UTacAICombatService* GetAICombatService() const { return AICombatService; }

	// Turn order queries
	AUnit* GetCurrentUnit() const;
	TArray<AUnit*> GetRemainingUnits(int32 TruncList = -1) const;
	int32 GetUnitInitiative(AUnit* Unit) const;
	bool HasWaited(const AUnit* Unit) const;
	EUnitTurnState GetTurnState(const AUnit* Unit) const;

	UFUNCTION(BlueprintCallable)
	void GridAvailable();
	UFUNCTION(BlueprintCallable)
	void OnPresentationComplete();

	// Builds + plays the spine slice appended since LastPresentedEventId. Returns true if playback is still
	// running (caller should park until OnPresentationComplete); false if there was nothing to play or it
	// finished immediately, in which case OnPresentationComplete is not forwarded to the current state.
	bool PresentPendingSlice();

private:
	struct FTransitionRecord
	{
		ETurnState From;
		ETurnState To;
		FString    Trigger;
		int32      Round;
		FString    UnitName;
	};

	UFUNCTION()
	void HandleUnitDied(AUnit* Unit);

	void InitializeStates();
	void TransitionToState(ETurnState NextState);
	void AttemptTransition();
	void AttemptTransition(int32 Depth);

	void RecordPhase(ETurnState State);
	void RecordTransition(ETurnState From, ETurnState To);
	void RecordEvent(const FString& Event);
	void DumpInfiniteLoopDiagnostics() const;

	void ReloadTurnOrder();
	void BroadcastRoundStart();
	void BroadcastRoundEnd();
	void BroadcastTurnStart();
	void BroadcastTurnEnd();
	void BroadcastBattleStart();
	void BroadcastBattleEnd();

	static constexpr int32 KPhaseHistorySize     = 20;
	static constexpr int32 KTransitionRecordSize = 10;
	static constexpr int32 KEventHistorySize     = 20;

	TUniquePtr<FTacTurnOrder> TurnOrder;
	TMap<ETurnState, TUniquePtr<FTacTurnState>> States;
	TUniquePtr<FTacCategoryLogger> TurnLogger;
	TUniquePtr<FTacCategoryLogger> AILogger;
	FTacTurnState* CurrentState = nullptr;
	ETurnState CurrentStateEnum = ETurnState::EBattleInitializationState;
	int32 CurrentRound = 0;
	bool bBattleStarted = false;
	UTacGridSubsystem* GridSubsystem = nullptr;
	UPROPERTY()
	TObjectPtr<UTacAICombatService> AICombatService;
	UPROPERTY()
	TObjectPtr<UTacticalPresentationBuilder> PresentationBuilder;

	FGuid LastPresentedEventId;          // spine cursor: last event already converted+played
	bool  bAwaitingPresentation = false; // subsystem-level park flag (between-state gate)
	bool  bStartingPlayback = false;     // completion arriving now is synchronous and must not re-enter

	TArray<ETurnState>        PhaseHistory;
	TArray<FTransitionRecord> TransitionHistory;
	TArray<FString>           EventHistory;
	int32                     PhaseHistoryIdx      = 0;
	int32                     TransitionHistoryIdx = 0;
	int32                     EventHistoryIdx      = 0;
	FString                   PendingTrigger;

	int32  CurrentTurnNumber = 0;
};
