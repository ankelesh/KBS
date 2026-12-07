#include "UI/Tactical/HUD/Snapshots/ActiveAbilitySlotSnapshot.h"
#include "GameMechanics/Units/Abilities/UnitAbility.h"
#include "GameMechanics/Units/Abilities/AbilityDisplayData.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UActiveAbilitySlotSnapshot::SetupFromAbility(UUnitAbility* Ability)
{
	if (!Ability)
	{
		Clear();
		return;
	}

	const FAbilityDisplayData DisplayData = Ability->GetAbilityDisplayData();
	Show(DisplayData.Icon, Ability->HasExplicitUses(), DisplayData.RemainingUses, DisplayData.MaxUses,
	     DisplayData.AbilityName, DisplayData.Description, DisplayData.TargetingInfo);
}

void UActiveAbilitySlotSnapshot::SetupFromViewModel(const UAbilityViewModel* Ability)
{
	checkf(Ability, TEXT("UActiveAbilitySlotSnapshot::SetupFromViewModel - Ability is null"));
	const FAbilityUsesView& Uses = Ability->GetUses();
	Show(Ability->GetIcon(), Uses.bShown, Uses.Remaining, Uses.Maximum,
	     Ability->GetName(), Ability->GetDescription(), Ability->GetTargetingInfo());
}

void UActiveAbilitySlotSnapshot::Show(UTexture2D* Icon, const bool bShowUses, const int32 Remaining, const int32 Maximum,
                                      const FString& Name, const FString& Description, const FString& Targeting)
{
	if (AbilityIcon && Icon)
	{
		AbilityIcon->SetBrushFromTexture(Icon);
		AbilityIcon->SetVisibility(ESlateVisibility::Visible);
	}

	if (ChargesText)
	{
		if (bShowUses)
		{
			ChargesText->SetText(FText::FromString(FString::Printf(TEXT("%d/%d"), Remaining, Maximum)));
			ChargesText->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			ChargesText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	SetToolTipText(FText::Format(FText::FromString(TEXT("{0}\n{1}\n{2}")),
		FText::FromString(Name), FText::FromString(Description), FText::FromString(Targeting)));

	SetVisibility(ESlateVisibility::Visible);
}

void UActiveAbilitySlotSnapshot::Clear()
{
	if (AbilityIcon)
	{
		AbilityIcon->SetBrushFromTexture(nullptr);
		AbilityIcon->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (ChargesText)
	{
		ChargesText->SetText(FText::GetEmpty());
		ChargesText->SetVisibility(ESlateVisibility::Collapsed);
	}

	SetToolTipText(FText::GetEmpty());
	SetVisibility(ESlateVisibility::Collapsed);
}
