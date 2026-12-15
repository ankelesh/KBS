#include "Presentation/Core/Actions/TurnEventPresentationAction.h"
#include "Presentation/Core/PresentationSequencePlayer.h"

void UTurnEventPresentationAction::OnExecute(EPlaybackMode PlaybackMode)
{
	checkf(Context.Player, TEXT("UTurnEventPresentationAction: Player must not be null"));

	if (PlaybackMode == EPlaybackMode::Animated)
	{
		if (Context.Kind == ETurnChangeKind::Round)
		{
			Context.Player->OnRoundPresented.Broadcast();
		}
		else
		{
			Context.Player->OnTurnPresented.Broadcast(Context.TeamSide);
		}
	}

	FinishExecution(EVisualActionResult::Completed);
}

void UTurnEventPresentationAction::OnCleanup()
{
	FinishCleanup();
}
