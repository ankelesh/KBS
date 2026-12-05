#include "UI/Tactical/HUD/Labels/TurnCounterLabel.h"
#include "Components/TextBlock.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"

void UTurnCounterLabel::NativeConstruct()
{
	Super::NativeConstruct();

	// Get TurnSubsystem and bind to OnRoundStart
	if (UWorld* World = GetWorld())
	{
		TurnSubsystem = World->GetSubsystem<UTacTurnSubsystem>();
		if (TurnSubsystem)
		{
			TurnSubsystem->OnRoundStart.AddDynamic(this, &UTurnCounterLabel::OnRoundStarted);
			Refresh(); // Initial display
		}
	}
}

void UTurnCounterLabel::NativeDestruct()
{
	// Unbind from TurnSubsystem
	if (TurnSubsystem)
	{
		TurnSubsystem->OnRoundStart.RemoveDynamic(this, &UTurnCounterLabel::OnRoundStarted);
		TurnSubsystem = nullptr;
	}

	Super::NativeDestruct();
}

void UTurnCounterLabel::OnRoundStarted(int32 Turn)
{
	Refresh();
}

void UTurnCounterLabel::Refresh()
{
	if (!TurnSubsystem || !TurnNumber) return;

	int32 CurrentRound = TurnSubsystem->GetCurrentRound();
	TurnNumber->SetText(FText::AsNumber(CurrentRound));

	// Call BP hook for custom styling
	BP_OnTurnUpdated(CurrentRound);
}
