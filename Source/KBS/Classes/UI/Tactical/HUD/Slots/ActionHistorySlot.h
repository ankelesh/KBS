#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ActionHistorySlot.generated.h"

struct FActionHistoryDisplay;
class UImage;

// One framed icon of the action history widget. Informative only: shows a tooltip, never reacts to clicks.
UCLASS(Blueprintable)
class KBS_API UActionHistorySlot : public UUserWidget
{
	GENERATED_BODY()

public:
	// bCrossedOut draws the strike line over the icon (action the player must not repeat)
	void SetupSlot(const FActionHistoryDisplay& Display, const FLinearColor& FrameColor, bool bCrossedOut);

protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Frame;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Icon;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> StrikeLine;
};
