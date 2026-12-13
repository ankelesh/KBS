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
	return Result;
}

#undef LOCTEXT_NAMESPACE
