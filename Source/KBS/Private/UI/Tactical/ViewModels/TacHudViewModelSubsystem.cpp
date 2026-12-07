#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "UI/Tactical/ViewModels/CombatLogViewModel.h"
#include "UI/Tactical/ViewModels/TurnQueueViewModel.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacLogSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacSubsystemControl.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"

void UTacHudViewModelSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Control = Collection.InitializeDependency<UTacSubsystemControl>();
	TurnSubsystem = Collection.InitializeDependency<UTacTurnSubsystem>();
	LogSubsystem = Collection.InitializeDependency<UTacLogSubsystem>();
	checkf(Control && TurnSubsystem && LogSubsystem, TEXT("UTacHudViewModelSubsystem: tactical subsystems not found"));

	Battle = NewObject<UBattleViewModel>(this);
	Battle->SetRound(TurnSubsystem->GetCurrentRound());
	TurnQueue = NewObject<UTurnQueueViewModel>(this);

	CombatLog = NewObject<UCombatLogViewModel>(this);
	for (const FGuid& Id : LogSubsystem->GetSpine())
	{
		const FTacLogEvent* Event = LogSubsystem->GetEvent(Id);
		if (Event->State == ETacLogEventState::Closed)
		{
			CombatLog->AddLine(LogSubsystem->FormatEventText(*Event));
		}
	}
	LogSubsystem->OnEventClosed.AddDynamic(this, &UTacHudViewModelSubsystem::HandleLogEventClosed);

	Control->TurnReadyForStart.AddDynamic(this, &UTacHudViewModelSubsystem::HandleTurnReady);
	TurnSubsystem->OnRoundStart.AddDynamic(this, &UTacHudViewModelSubsystem::HandleRoundStart);
	TurnSubsystem->OnTurnStart.AddDynamic(this, &UTacHudViewModelSubsystem::HandleTurnStart);
	TurnSubsystem->OnTurnEnd.AddDynamic(this, &UTacHudViewModelSubsystem::HandleTurnEnd);
	TurnSubsystem->OnBattleEnd.AddDynamic(this, &UTacHudViewModelSubsystem::HandleBattleEnd);
	TurnSubsystem->OnTurnOrderChanged.AddUObject(this, &UTacHudViewModelSubsystem::RefreshTurnQueue);
}

void UTacHudViewModelSubsystem::Deinitialize()
{
	Control->TurnReadyForStart.RemoveDynamic(this, &UTacHudViewModelSubsystem::HandleTurnReady);
	TurnSubsystem->OnRoundStart.RemoveDynamic(this, &UTacHudViewModelSubsystem::HandleRoundStart);
	TurnSubsystem->OnTurnStart.RemoveDynamic(this, &UTacHudViewModelSubsystem::HandleTurnStart);
	TurnSubsystem->OnTurnEnd.RemoveDynamic(this, &UTacHudViewModelSubsystem::HandleTurnEnd);
	TurnSubsystem->OnBattleEnd.RemoveDynamic(this, &UTacHudViewModelSubsystem::HandleBattleEnd);
	TurnSubsystem->OnTurnOrderChanged.RemoveAll(this);
	LogSubsystem->OnEventClosed.RemoveDynamic(this, &UTacHudViewModelSubsystem::HandleLogEventClosed);
	for (UBattleTeam* Team : BoundTeams)
	{
		Team->OnUnitAdded.RemoveAll(this);
	}
	Super::Deinitialize();
}

UUnitViewModel* UTacHudViewModelSubsystem::GetUnit(const AUnit* Unit) const
{
	checkf(Unit, TEXT("UTacHudViewModelSubsystem::GetUnit: unit is null"));
	const TObjectPtr<UUnitViewModel>* ViewModel = Units.Find(Unit->GetUnitID());
	checkf(ViewModel, TEXT("UTacHudViewModelSubsystem::GetUnit: no ViewModel for %s"), *Unit->GetName());
	return *ViewModel;
}

const TArray<TObjectPtr<UUnitViewModel>>& UTacHudViewModelSubsystem::GetTeam(const ETeamSide Side) const
{
	return Side == ETeamSide::Attacker ? Attackers : Defenders;
}

void UTacHudViewModelSubsystem::SetHoveredUnit(const AUnit* Unit)
{
	Battle->SetHoveredUnit(Unit ? GetUnit(Unit) : nullptr);
}

UUnitAbility* UTacHudViewModelSubsystem::ResolveAbility(const UAbilityViewModel* ViewModel) const
{
	checkf(ViewModel, TEXT("UTacHudViewModelSubsystem::ResolveAbility: ViewModel is null"));
	return ViewModel->Ability;
}

void UTacHudViewModelSubsystem::HandleTurnReady()
{
	checkf(!bReady, TEXT("UTacHudViewModelSubsystem: TurnReadyForStart fired twice"));
	UTacGridSubsystem* GridSubsystem = GetWorld()->GetSubsystem<UTacGridSubsystem>();
	checkf(GridSubsystem, TEXT("UTacHudViewModelSubsystem: TacGridSubsystem not found"));

	Battle->SetPlayerSide(GridSubsystem->GetPlayerTeam()->GetTeamSide());
	BindTeam(GridSubsystem->GetAttackerTeam());
	BindTeam(GridSubsystem->GetDefenderTeam());
	bReady = true;
}

void UTacHudViewModelSubsystem::BindTeam(UBattleTeam* Team)
{
	for (AUnit* Unit : Team->GetUnits())
	{
		AddUnit(Unit);
	}
	Team->OnUnitAdded.AddUObject(this, &UTacHudViewModelSubsystem::HandleTeamUnitAdded);
	BoundTeams.Add(Team);
}

UUnitViewModel* UTacHudViewModelSubsystem::AddUnit(AUnit* Unit)
{
	UUnitViewModel* ViewModel = NewObject<UUnitViewModel>(this);
	ViewModel->Bind(Unit, Unit->GetTeamSide() == Battle->GetPlayerSide());
	Units.Add(Unit->GetUnitID(), ViewModel);
	(Unit->GetTeamSide() == ETeamSide::Attacker ? Attackers : Defenders).Add(ViewModel);
	return ViewModel;
}

void UTacHudViewModelSubsystem::HandleTeamUnitAdded(AUnit* Unit)
{
	OnUnitAdded.Broadcast(AddUnit(Unit));
}

void UTacHudViewModelSubsystem::HandleRoundStart(const int32 Round)
{
	Battle->SetRound(Round);
}

void UTacHudViewModelSubsystem::HandleTurnStart(AUnit* Unit)
{
	RefreshTurnStates();
	Battle->SetCurrentUnit(Unit ? GetUnit(Unit) : nullptr);
	RefreshTurnQueue();
}

void UTacHudViewModelSubsystem::HandleTurnEnd(AUnit* Unit)
{
	RefreshTurnStates();
}

void UTacHudViewModelSubsystem::HandleLogEventClosed(const FString& EventText)
{
	CombatLog->AddLine(EventText);
}

void UTacHudViewModelSubsystem::HandleBattleEnd(UBattleTeam* WinnerTeam)
{
	FBattleResultView Result;
	Result.bOver = true;
	Result.bDraw = WinnerTeam == nullptr;
	if (WinnerTeam)
	{
		Result.WinnerSide = WinnerTeam->GetTeamSide();
		Result.bPlayerWon = Result.WinnerSide == Battle->GetPlayerSide();
	}
	Battle->SetResult(Result);
}

void UTacHudViewModelSubsystem::RefreshTurnStates()
{
	for (const TPair<FGuid, TObjectPtr<UUnitViewModel>>& Pair : Units)
	{
		Pair.Value->RefreshTurnState(TurnSubsystem);
	}
}

FTurnQueueEntry UTacHudViewModelSubsystem::MakeQueueEntry(AUnit* Unit) const
{
	FTurnQueueEntry Entry;
	Entry.Unit = GetUnit(Unit);
	Entry.Initiative = TurnSubsystem->GetUnitInitiative(Unit);
	Entry.bWaiting = TurnSubsystem->HasWaited(Unit);
	return Entry;
}

void UTacHudViewModelSubsystem::RefreshTurnQueue()
{
	FTurnQueueView Queue;
	if (AUnit* CurrentUnit = TurnSubsystem->GetCurrentUnit())
	{
		Queue.Current = MakeQueueEntry(CurrentUnit);
	}
	for (AUnit* Unit : TurnSubsystem->GetRemainingUnits())
	{
		Queue.Upcoming.Add(MakeQueueEntry(Unit));
	}
	TurnQueue->SetQueue(Queue);
}
