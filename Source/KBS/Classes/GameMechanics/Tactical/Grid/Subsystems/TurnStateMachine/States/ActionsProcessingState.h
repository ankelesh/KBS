#pragma once
#include "TacTurnState.h"
#include "GameplayTypes/GridCoordinates.h"

class UTacAbilityExecutorService;
class UTacGridSubsystem;

class FActionsProcessingState : public FTacTurnState
{
public:
	virtual void Enter() override;
	virtual void CellClicked(FTacCoordinates Cell) override;
	virtual void AbilityClicked(UUnitAbility* Ability) override;
	virtual void OnPresentationComplete() override;
	virtual ETurnState NextState() override;
	virtual TArray<FTacCoordinates> GetSelectableCells() const override;

	explicit FActionsProcessingState(UTacTurnSubsystem* Parent) : FTacTurnState(Parent) {}

private:
	void ExecuteAbilityOnTarget(FTacCoordinates TargetCell);
	void CheckAbilitiesAndSetupTurn();
	bool IsAIUnit(AUnit* Unit) const;
	void HandleAITurn(AUnit* Unit);
	UTacGridSubsystem* GetGridSubsystem() const;
	UTacAbilityExecutorService* GetExecutorService() const;

	// Highlighted targets of the equipped ability; meaningful only while awaiting input.
	TArray<FTacCoordinates> SelectableCells;
};
