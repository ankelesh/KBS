#include "UI/Common/UiSound.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

void KbsUiSound::Click(const UObject* WorldContext)
{
	UKbsAudioSubsystem::PlayUI(WorldContext, TAG_AUDIO_UI_CLICK);
}

void KbsUiSound::Hover(const UObject* WorldContext)
{
	UKbsAudioSubsystem::PlayUI(WorldContext, TAG_AUDIO_UI_HOVER);
}

void KbsUiSound::DragPick(const UObject* WorldContext)
{
	UKbsAudioSubsystem::PlayUI(WorldContext, TAG_AUDIO_UI_DRAG_PICK);
}

void KbsUiSound::DragDrop(const UObject* WorldContext)
{
	UKbsAudioSubsystem::PlayUI(WorldContext, TAG_AUDIO_UI_DRAG_DROP);
}

void KbsUiSound::PopupOpen(const UObject* WorldContext)
{
	UKbsAudioSubsystem::PlayUI(WorldContext, TAG_AUDIO_UI_POPUP_OPEN);
}

void KbsUiSound::PopupClose(const UObject* WorldContext)
{
	UKbsAudioSubsystem::PlayUI(WorldContext, TAG_AUDIO_UI_POPUP_CLOSE);
}
