#include "Presentation/Tactical/Audio/TacAudioDirectorSubsystem.h"

#include "Audio/AudioSceneDefinition.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"
#include "Presentation/Tactical/TacTurnPresentationSubsystem.h"

void UTacAudioDirectorSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	GridSubsystem = InWorld.GetSubsystem<UTacGridSubsystem>();
	TurnPresentation = InWorld.GetSubsystem<UTacTurnPresentationSubsystem>();
	TurnSubsystem = InWorld.GetSubsystem<UTacTurnSubsystem>();
	checkf(GridSubsystem && TurnPresentation && TurnSubsystem, TEXT("TacAudioDirectorSubsystem: tactical subsystems not found"));

	TurnPresentation->OnRoundPresented.AddDynamic(this, &UTacAudioDirectorSubsystem::HandleRoundPresented);
	TurnPresentation->OnTurnPresented.AddDynamic(this, &UTacAudioDirectorSubsystem::HandleTurnPresented);
	// The end state is entered only after the last slice is presented.
	TurnSubsystem->OnBattleEnd.AddDynamic(this, &UTacAudioDirectorSubsystem::HandleBattleEnd);
	// Input feedback, not a world sound: nothing is presented for a refused target.
	TurnSubsystem->OnTargetRejected.AddUObject(this, &UTacAudioDirectorSubsystem::HandleTargetRejected);
}

void UTacAudioDirectorSubsystem::Deinitialize()
{
	if (TurnPresentation)
	{
		TurnPresentation->OnRoundPresented.RemoveDynamic(this, &UTacAudioDirectorSubsystem::HandleRoundPresented);
		TurnPresentation->OnTurnPresented.RemoveDynamic(this, &UTacAudioDirectorSubsystem::HandleTurnPresented);
	}
	if (TurnSubsystem)
	{
		TurnSubsystem->OnBattleEnd.RemoveDynamic(this, &UTacAudioDirectorSubsystem::HandleBattleEnd);
		TurnSubsystem->OnTargetRejected.RemoveAll(this);
	}
	Super::Deinitialize();
}

void UTacAudioDirectorSubsystem::HandleRoundPresented()
{
	if (bBattleSceneStarted)
	{
		return;
	}

	UKbsAudioSubsystem* Audio = GetWorld()->GetGameInstance()->GetSubsystem<UKbsAudioSubsystem>();
	Audio->SetScene(GridSubsystem->GetAudioScene());
	Audio->PlayStinger(TAG_AUDIO_STINGER_BATTLE_START);
	Audio->HoldMusicForStinger();
	bBattleSceneStarted = true;
}

void UTacAudioDirectorSubsystem::HandleTurnPresented(ETeamSide TeamSide)
{
	UKbsAudioSubsystem* Audio = GetWorld()->GetGameInstance()->GetSubsystem<UKbsAudioSubsystem>();
	// The turn cue is the least important stinger: it never cuts another off.
	if (TeamSide == GridSubsystem->GetPlayerTeam()->GetTeamSide() && !Audio->IsStingerPlaying())
	{
		Audio->PlayStinger(TAG_AUDIO_STINGER_TURN_START);
	}
}

void UTacAudioDirectorSubsystem::HandleTargetRejected()
{
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_DENIED);
}

void UTacAudioDirectorSubsystem::HandleBattleEnd(UBattleTeam* WinnerTeam)
{
	UKbsAudioSubsystem* Audio = GetWorld()->GetGameInstance()->GetSubsystem<UKbsAudioSubsystem>();
	Audio->SetScene(nullptr);
	if (!WinnerTeam)
	{
		Audio->PlayStinger(TAG_AUDIO_STINGER_DRAW);
	}
	else if (WinnerTeam == GridSubsystem->GetPlayerTeam())
	{
		Audio->PlayStinger(TAG_AUDIO_STINGER_VICTORY);
	}
	else
	{
		Audio->PlayStinger(TAG_AUDIO_STINGER_DEFEAT);
	}
}
