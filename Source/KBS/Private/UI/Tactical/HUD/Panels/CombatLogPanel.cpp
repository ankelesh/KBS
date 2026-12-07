#include "UI/Tactical/HUD/Panels/CombatLogPanel.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/ScrollBox.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "TimerManager.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacLogSubsystem.h"

void UCombatLogPanel::SetStyle(const UHudVisualDefinition* InHudVisual)
{
	checkf(InHudVisual, TEXT("UCombatLogPanel: HUD visual definition is null"));
	HudVisual = InHudVisual;

	FSlateFontInfo Font = LogText->GetFont();
	Font.Size = HudVisual->CombatLog.FontSize;
	LogText->SetFont(Font);
	FSlateFontInfo CaptionFont = ToggleCaption->GetFont();
	CaptionFont.Size = HudVisual->CombatLog.FontSize;
	ToggleCaption->SetFont(CaptionFont);

	SetCollapsed(HudVisual->CombatLog.bCollapsedByDefault);
}

void UCombatLogPanel::NativeConstruct()
{
	Super::NativeConstruct();

	LogSubsystem = GetWorld()->GetSubsystem<UTacLogSubsystem>();
	checkf(LogSubsystem, TEXT("UCombatLogPanel::NativeConstruct - TacLogSubsystem not found"));

	ToggleButton->OnClicked.AddDynamic(this, &UCombatLogPanel::HandleToggleClicked);

	// Events sealed before the HUD appeared
	for (const FGuid& Id : LogSubsystem->GetSpine())
	{
		const FTacLogEvent* Event = LogSubsystem->GetEvent(Id);
		if (Event->State == ETacLogEventState::Closed)
		{
			Accumulated += LogSubsystem->FormatEventText(*Event) + TEXT("\n");
		}
	}
	LogText->SetText(FText::FromString(Accumulated));
	ScrollToEndNextTick();

	LogSubsystem->OnEventClosed.AddDynamic(this, &UCombatLogPanel::HandleEventClosed);
}

void UCombatLogPanel::NativeDestruct()
{
	LogSubsystem->OnEventClosed.RemoveDynamic(this, &UCombatLogPanel::HandleEventClosed);
	ToggleButton->OnClicked.RemoveDynamic(this, &UCombatLogPanel::HandleToggleClicked);
	Super::NativeDestruct();
}

void UCombatLogPanel::HandleToggleClicked()
{
	SetCollapsed(!bCollapsed);
}

void UCombatLogPanel::HandleEventClosed(const FString& EventText)
{
	Accumulated += EventText + TEXT("\n");
	LogText->SetText(FText::FromString(Accumulated));
	ScrollToEndNextTick();
}

// The scroll extent is only updated by the next layout pass
void UCombatLogPanel::ScrollToEndNextTick()
{
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]() { LogScroll->ScrollToEnd(); }));
}

void UCombatLogPanel::SetCollapsed(const bool bInCollapsed)
{
	checkf(HudVisual, TEXT("UCombatLogPanel: SetStyle must precede SetCollapsed"));
	bCollapsed = bInCollapsed;
	LogScroll->SetVisibility(bCollapsed ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	ToggleCaption->SetText(bCollapsed ? HudVisual->CombatLog.ExpandCaption : HudVisual->CombatLog.CollapseCaption);
}
