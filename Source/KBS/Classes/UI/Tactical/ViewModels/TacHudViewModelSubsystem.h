#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GameplayTypes/TeamConstants.h"
#include "TacHudViewModelSubsystem.generated.h"

class AUnit;
class UAbilityViewModel;
class UUnitAbility;
class UBattleTeam;
class UBattleViewModel;
class UCombatLogViewModel;
class UTacLogSubsystem;
class UTurnQueueViewModel;
struct FTurnQueueEntry;
class UUnitViewModel;
class UTacSubsystemControl;
class UTacTurnSubsystem;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnUnitViewModelAdded, UUnitViewModel*);

// Owns the tactical HUD ViewModels and feeds them from gameplay events.
// Unit ViewModels are built at TurnReadyForStart, so they exist before ReadyForStart builds the HUD.
// ViewModels live as long as the world, like the units and components they subscribe to, so their
// gameplay subscriptions are never removed; only the subsystem's own ones are, in Deinitialize.
UCLASS()
class KBS_API UTacHudViewModelSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	// Units added after the initial build (summons)
	FOnUnitViewModelAdded OnUnitAdded;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool IsReady() const { return bReady; }

	UBattleViewModel* GetBattle() const { return Battle; }
	UTurnQueueViewModel* GetTurnQueue() const { return TurnQueue; }
	UCombatLogViewModel* GetCombatLog() const { return CombatLog; }
	UUnitViewModel* GetUnit(const AUnit* Unit) const;
	// In team order, dead units included
	const TArray<TObjectPtr<UUnitViewModel>>& GetTeam(ETeamSide Side) const;

	// Input from the controller; the hovered unit stays shown until another one is hovered
	void SetHoveredUnit(const AUnit* Unit);

	// Turns an ability chosen in the HUD into the ability the turn subsystem acts on
	UUnitAbility* ResolveAbility(const UAbilityViewModel* ViewModel) const;

private:
	UFUNCTION()
	void HandleTurnReady();
	UFUNCTION()
	void HandleRoundStart(int32 Round);
	UFUNCTION()
	void HandleTurnStart(AUnit* Unit);
	UFUNCTION()
	void HandleTurnEnd(AUnit* Unit);
	UFUNCTION()
	void HandleLogEventClosed(const FString& EventText);
	UFUNCTION()
	void HandleBattleEnd(UBattleTeam* WinnerTeam);

	void HandleTeamUnitAdded(AUnit* Unit);
	void BindTeam(UBattleTeam* Team);
	UUnitViewModel* AddUnit(AUnit* Unit);
	void RefreshTurnStates();
	void RefreshTurnQueue();
	FTurnQueueEntry MakeQueueEntry(AUnit* Unit) const;

	UPROPERTY()
	TObjectPtr<UTacSubsystemControl> Control;

	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem;

	UPROPERTY()
	TObjectPtr<UTacLogSubsystem> LogSubsystem;

	UPROPERTY()
	TObjectPtr<UBattleViewModel> Battle;

	UPROPERTY()
	TObjectPtr<UTurnQueueViewModel> TurnQueue;

	UPROPERTY()
	TObjectPtr<UCombatLogViewModel> CombatLog;

	UPROPERTY()
	TMap<FGuid, TObjectPtr<UUnitViewModel>> Units;

	UPROPERTY()
	TArray<TObjectPtr<UUnitViewModel>> Attackers;

	UPROPERTY()
	TArray<TObjectPtr<UUnitViewModel>> Defenders;

	// Teams whose OnUnitAdded this subsystem listens to
	UPROPERTY()
	TArray<TObjectPtr<UBattleTeam>> BoundTeams;

	bool bReady = false;
};
