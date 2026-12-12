#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"

#define LOCTEXT_NAMESPACE "HudVisualValidation"

EDataValidationResult UHudVisualDefinition::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	auto AddError = [&Context, &Result](const FText& Error)
	{
		Context.AddError(Error);
		Result = EDataValidationResult::Invalid;
	};

	if (!Theme)
	{
		AddError(LOCTEXT("NoTheme", "Theme is not set"));
		return Result;
	}

	const TMap<FGameplayTag, TObjectPtr<UTexture2D>>& Icons = Theme->ActionHistory.ActionIcons;
	for (const TPair<FGameplayTag, FText>& Name : ActionHistoryConfig.ActionNames)
	{
		const FText Action = FText::FromString(Name.Key.ToString());
		if (Name.Value.IsEmpty())
		{
			AddError(FText::Format(LOCTEXT("EmptyName", "Action {0} has an empty name"), Action));
		}
		if (!Icons.FindRef(Name.Key))
		{
			AddError(FText::Format(LOCTEXT("NoIcon", "Action {0} has no icon in the theme"), Action));
		}
	}
	for (const TPair<FGameplayTag, TObjectPtr<UTexture2D>>& Icon : Icons)
	{
		if (!ActionHistoryConfig.ActionNames.Contains(Icon.Key))
		{
			AddError(FText::Format(LOCTEXT("NoName", "Action {0} has an icon in the theme but no name"), FText::FromString(Icon.Key.ToString())));
		}
	}
	return Result;
}

#undef LOCTEXT_NAMESPACE
