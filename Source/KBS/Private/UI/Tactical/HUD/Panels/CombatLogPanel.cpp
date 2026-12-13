#include "UI/Tactical/HUD/Panels/CombatLogPanel.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/ScrollBox.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "Components/Border.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/ViewModels/CombatLogViewModel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "TimerManager.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

namespace
{
	// Pixels from the end that still count as "at the end" (layout rounding)
	constexpr float FollowEndTolerance = 1.f;
}

void UCombatLogPanel::Init(const FTacticalHudContext& Context)
{
	HudVisual = Context.Visual;

	Frame->SetBrush(Context.Theme->CombatLog.FrameBrush);

	FSlateFontInfo Font = LogText->GetFont();
	Font.Size = Context.Theme->CombatLog.FontSize;
	LogText->SetFont(Font);
	FSlateFontInfo CaptionFont = ToggleCaption->GetFont();
	CaptionFont.Size = Context.Theme->CombatLog.FontSize;
	ToggleCaption->SetFont(CaptionFont);
	Context.Theme->PanelText.ApplyTo(*LogText);
	Context.Theme->PanelText.ApplyTo(*ToggleCaption);

	SetCollapsed(HudVisual->CombatLogConfig.bCollapsedByDefault);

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
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
	SetCollapsed(!bCollapsed);
}

void UCombatLogPanel::HandleLinesChanged()
{
	// A player reading older lines keeps the position
	const bool bFollowEnd = LogScroll->GetScrollOffset() >= LogScroll->GetScrollOffsetOfEnd() - FollowEndTolerance;
	LogText->SetText(FText::FromString(FString::Join(CombatLog->GetLines(), TEXT("\n"))));
	if (bFollowEnd)
	{
		ScrollToEndNextTick();
	}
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
	ToggleCaption->SetText(bCollapsed ? HudVisual->CombatLogConfig.ExpandCaption : HudVisual->CombatLogConfig.CollapseCaption);
}
