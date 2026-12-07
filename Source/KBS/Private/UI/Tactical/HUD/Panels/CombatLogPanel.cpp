#include "UI/Tactical/HUD/Panels/CombatLogPanel.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/ScrollBox.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/ViewModels/CombatLogViewModel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "TimerManager.h"

void UCombatLogPanel::Init(const FTacticalHudContext& Context)
{
	HudVisual = Context.Visual;

	FSlateFontInfo Font = LogText->GetFont();
	Font.Size = HudVisual->CombatLog.FontSize;
	LogText->SetFont(Font);
	FSlateFontInfo CaptionFont = ToggleCaption->GetFont();
	CaptionFont.Size = HudVisual->CombatLog.FontSize;
	ToggleCaption->SetFont(CaptionFont);

	SetCollapsed(HudVisual->CombatLog.bCollapsedByDefault);

	// Init reruns when the HUD is re-constructed
	Accumulated.Reset();
	ShownLines = 0;
	CombatLog = Context.ViewModels->GetCombatLog();
	Bindings.Reset();
	Bindings.Bind(CombatLog, UCombatLogViewModel::FFieldNotificationClassDescriptor::Lines, this, &ThisClass::HandleLinesChanged);
}

void UCombatLogPanel::NativeConstruct()
{
	Super::NativeConstruct();
	ToggleButton->OnClicked.AddDynamic(this, &UCombatLogPanel::HandleToggleClicked);
}

void UCombatLogPanel::NativeDestruct()
{
	Bindings.Reset();
	ToggleButton->OnClicked.RemoveDynamic(this, &UCombatLogPanel::HandleToggleClicked);
	Super::NativeDestruct();
}

void UCombatLogPanel::HandleToggleClicked()
{
	SetCollapsed(!bCollapsed);
}

void UCombatLogPanel::HandleLinesChanged()
{
	const TArray<FString>& Lines = CombatLog->GetLines();
	for (; ShownLines < Lines.Num(); ++ShownLines)
	{
		Accumulated += Lines[ShownLines] + TEXT("\n");
	}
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
	bCollapsed = bInCollapsed;
	LogScroll->SetVisibility(bCollapsed ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	ToggleCaption->SetText(bCollapsed ? HudVisual->CombatLog.ExpandCaption : HudVisual->CombatLog.CollapseCaption);
}
