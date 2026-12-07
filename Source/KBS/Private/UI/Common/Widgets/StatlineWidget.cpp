#include "UI/Common/Widgets/StatlineWidget.h"
#include "Components/HorizontalBox.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"

namespace
{
	FText FormatPercent(const int32 Value)
	{
		return FText::Format(NSLOCTEXT("Statline", "Percent", "{0}%"), FText::AsNumber(Value));
	}
}

void UStatlineWidget::SetStyle(const FStatlineStyle& NewStyle)
{
	Style = NewStyle;
	for (UImage* Image : StatusImages)
	{
		Image->SetDesiredSizeOverride(Style.StatusIconSize);
	}
}

void UStatlineWidget::ApplySetup(const FStatlineSetup& Setup)
{
	InitiativeText->SetText(FText::AsNumber(Setup.Initiative));
	AccuracyText->SetText(FormatPercent(Setup.AccuracyPercent));

	const bool bHasResistance = Setup.DamageResistancePercent != 0;
	DamageResistanceChip->SetVisibility(bHasResistance ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	DamageResistanceText->SetText(FormatPercent(Setup.DamageResistancePercent));

	for (int32 Index = 0; Index < Setup.Statuses.Num(); ++Index)
	{
		const EUnitStatus Status = Setup.Statuses[Index];
		TObjectPtr<UTexture2D> const* Icon = Style.StatusIcons.Find(Status);
		checkf(Icon && *Icon, TEXT("UStatlineWidget: no icon for status %d"), static_cast<int32>(Status));
		if (!StatusImages.IsValidIndex(Index))
		{
			UImage* NewImage = WidgetTree->ConstructWidget<UImage>();
			NewImage->SetDesiredSizeOverride(Style.StatusIconSize);
			StatusContainer->AddChildToHorizontalBox(NewImage);
			StatusImages.Add(NewImage);
		}
		UImage* Image = StatusImages[Index];
		Image->SetBrushFromTexture(*Icon);
		Image->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	for (int32 Index = Setup.Statuses.Num(); Index < StatusImages.Num(); ++Index)
	{
		StatusImages[Index]->SetVisibility(ESlateVisibility::Collapsed);
	}
}
