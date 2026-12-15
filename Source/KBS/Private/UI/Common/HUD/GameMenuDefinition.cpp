#include "UI/Common/HUD/GameMenuDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"

#define LOCTEXT_NAMESPACE "GameMenuValidation"

const UTacticalHudTheme& UGameMenuDefinition::GetTheme() const
{
	checkf(Theme, TEXT("Theme is not set in the game menu definition"));
	return *Theme;
}

EDataValidationResult UGameMenuDefinition::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Result = Super::IsDataValid(Context);
	if (!Theme)
	{
		Context.AddError(LOCTEXT("NoTheme", "Theme is not set"));
		return EDataValidationResult::Invalid;
	}

	EDataValidationResult CaptionResult = Result;
	for (uint8 Index = 0; Index < static_cast<uint8>(EKbsAudioChannel::Count); ++Index)
	{
		const EKbsAudioChannel Channel = static_cast<EKbsAudioChannel>(Index);
		const FText* Caption = ChannelCaptions.Find(Channel);
		if (!Caption || Caption->IsEmpty())
		{
			Context.AddError(FText::Format(LOCTEXT("NoChannelCaption", "Channel caption is missing or empty: {0}"),
				UEnum::GetDisplayValueAsText(Channel)));
			CaptionResult = EDataValidationResult::Invalid;
		}
	}
	return CaptionResult;
}

#undef LOCTEXT_NAMESPACE
