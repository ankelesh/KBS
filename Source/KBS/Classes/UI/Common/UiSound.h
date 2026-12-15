#pragma once
#include "CoreMinimal.h"

// Fire-and-forget feedback sounds for widgets: the only place UI code reaches the audio layer for clicks.
namespace KbsUiSound
{
	KBS_API void Click(const UObject* WorldContext);
	KBS_API void Hover(const UObject* WorldContext);
	KBS_API void DragPick(const UObject* WorldContext);
	KBS_API void DragDrop(const UObject* WorldContext);
	KBS_API void PopupOpen(const UObject* WorldContext);
	KBS_API void PopupClose(const UObject* WorldContext);
}
