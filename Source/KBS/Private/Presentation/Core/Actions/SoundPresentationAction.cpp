#include "Presentation/Core/Actions/SoundPresentationAction.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void USoundPresentationAction::OnExecute(EPlaybackMode PlaybackMode)
{
	checkf(Context.Sound, TEXT("USoundPresentationAction: Sound must not be null"));

	checkf(Context.Actor, TEXT("USoundPresentationAction: Actor must not be null"));

	if (PlaybackMode == EPlaybackMode::Animated)
	{
		UGameplayStatics::PlaySoundAtLocation(Context.Actor, Context.Sound, Context.Actor->GetActorLocation());
	}

	FinishExecution(EVisualActionResult::Completed);
}

void USoundPresentationAction::OnCleanup()
{
	FinishCleanup();
}
