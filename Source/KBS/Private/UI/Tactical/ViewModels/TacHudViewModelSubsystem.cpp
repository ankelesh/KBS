#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"

void UTacHudViewModelSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	TurnSubsystem = Collection.InitializeDependency<UTacTurnSubsystem>();
	checkf(TurnSubsystem, TEXT("UTacHudViewModelSubsystem: TacTurnSubsystem not found"));

	Battle = NewObject<UBattleViewModel>(this);
	Battle->SetRound(TurnSubsystem->GetCurrentRound());
	TurnSubsystem->OnRoundStart.AddDynamic(this, &UTacHudViewModelSubsystem::HandleRoundStart);
}

void UTacHudViewModelSubsystem::Deinitialize()
{
	TurnSubsystem->OnRoundStart.RemoveDynamic(this, &UTacHudViewModelSubsystem::HandleRoundStart);
	Super::Deinitialize();
}

void UTacHudViewModelSubsystem::HandleRoundStart(const int32 Round)
{
	Battle->SetRound(Round);
}
