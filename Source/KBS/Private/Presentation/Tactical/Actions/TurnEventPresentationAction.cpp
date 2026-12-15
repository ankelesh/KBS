#include "Presentation/Tactical/Actions/TurnEventPresentationAction.h"
#include "Presentation/Tactical/TacTurnPresentationSubsystem.h"

void UTurnEventPresentationAction::OnExecute(EPlaybackMode PlaybackMode)
{
	checkf(Context.Announcer, TEXT("UTurnEventPresentationAction: Announcer must not be null"));

	if (PlaybackMode == EPlaybackMode::Animated)
	{
		if (Context.Kind == ETurnChangeKind::Round)
		{
			Context.Announcer->OnRoundPresented.Broadcast();
		}
		else
		{
			Context.Announcer->OnTurnPresented.Broadcast(Context.TeamSide);
		}
	}

	FinishExecution(EVisualActionResult::Completed);
}

void UTurnEventPresentationAction::OnCleanup()
{
	FinishCleanup();
}
