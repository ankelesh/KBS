#include "UI/Tactical/HUD/Snapshots/ActiveAbilitySlotSnapshot.h"
#include "UI/Tactical/ViewModels/AbilityViewModel.h"
#include "UI/Tactical/HUD/Slots/ActiveAbilitySlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UActiveAbilitySlotSnapshot::SetupFromViewModel(const UAbilityViewModel* Ability)
{
	checkf(Ability, TEXT("UActiveAbilitySlotSnapshot::SetupFromViewModel - Ability is null"));
	const FAbilityUsesView& Uses = Ability->GetUses();
	Show(Ability->GetIcon(), Uses.bShown, Uses.Remaining, Uses.Maximum,
	     Ability->GetName(), Ability->GetDescription(), Ability->GetTargetingInfo());
}

void UActiveAbilitySlotSnapshot::Show(UTexture2D* Icon, const bool bShowUses, const int32 Remaining, const int32 Maximum,
                                      const FText& Name, const FText& Description, const FText& Targeting)
{
	// Pooled slots are reused without Clear, so an icon-less ability must hide the previous icon
	if (AbilityIcon)
	{
		AbilityIcon->SetBrushFromTexture(Icon);
		AbilityIcon->SetVisibility(Icon ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (ChargesText)
	{
		if (bShowUses)
		{
			ChargesText->SetText(FormatAbilityUses(Remaining, Maximum));
			ChargesText->SetVisibility(ESlateVisibility::Visible);
		}
		else
		{
			ChargesText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	static const FTextFormat TooltipFormat(NSLOCTEXT("ActiveAbilitySlotSnapshot", "Tooltip", "{0}\n{1}\n{2}"));
	SetToolTipText(FText::Format(TooltipFormat, Name, Description, Targeting));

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
