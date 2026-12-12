#include "UI/Tactical/HUD/Labels/TurnCounterLabel.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"

void UTurnCounterLabel::NativeConstruct()
{
	Super::NativeConstruct();
	ToggleButton->OnClicked.AddDynamic(this, &UTurnCounterLabel::HandleToggleClicked);
}

void UTurnCounterLabel::NativeDestruct()
{
	ToggleButton->OnClicked.RemoveDynamic(this, &UTurnCounterLabel::HandleToggleClicked);
	Bindings.Reset();

	Super::NativeDestruct();
}

void UTurnCounterLabel::SetStyle(const UTacticalHudTheme* Theme, const UHudVisualDefinition* InHudVisual)
{
	checkf(InHudVisual, TEXT("UTurnCounterLabel: HUD visual definition is null"));
	HudVisual = InHudVisual;
	TurnBorder->SetBrush(Theme->TurnQueue.TurnLabelBrush);
	Explanation->SetText(HudVisual->TurnQueueConfig.TurnCaption);
}

void UTurnCounterLabel::SetCollapsed(const bool bCollapsed)
{
	checkf(HudVisual, TEXT("UTurnCounterLabel: SetStyle must precede SetCollapsed"));
	ToggleGlyph->SetText(bCollapsed ? HudVisual->TurnQueueConfig.ExpandGlyph : HudVisual->TurnQueueConfig.CollapseGlyph);
}

void UTurnCounterLabel::HandleToggleClicked()
{
	OnToggleClicked.Broadcast();
}

void UTurnCounterLabel::SetViewModel(UBattleViewModel* InBattle)
{
	checkf(InBattle, TEXT("UTurnCounterLabel: Battle ViewModel is null"));
	Bindings.Reset();
	Battle = InBattle;
	Bindings.Bind(Battle, UBattleViewModel::FFieldNotificationClassDescriptor::Round, this, &UTurnCounterLabel::HandleRoundChanged);
}

void UTurnCounterLabel::HandleRoundChanged()
{
	const int32 Round = Battle->GetRound();
	TurnNumber->SetText(FText::AsNumber(Round));
	BP_OnTurnUpdated(Round);
}
