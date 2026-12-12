#include "UI/Tactical/HUD/Panels/ActionHistoryPanel.h"
#include "UI/Tactical/HUD/Slots/ActionHistorySlot.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "Components/Border.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"

void UActionHistoryPanel::NativeConstruct()
{
	Super::NativeConstruct();
	SequenceSlots.Init(*this, SequenceSlotClass, *SequenceRow);
}

void UActionHistoryPanel::NativeDestruct()
{
	BattleBindings.Reset();
	UnitBindings.Reset();
	SequenceSlots.Release();
	Super::NativeDestruct();
}

void UActionHistoryPanel::Init(const FTacticalHudContext& Context)
{
	Style = Context.Theme->ActionHistory;
	Config = Context.Visual->ActionHistoryConfig;
	HistoryCard->SetBrush(Context.Theme->MechanicCardBrush);
	Context.Theme->PanelText.ApplyTo(*HistoryHeader);
	Battle = Context.ViewModels->GetBattle();
	BattleBindings.Reset();
	BattleBindings.Bind(Battle, UBattleViewModel::FFieldNotificationClassDescriptor::CurrentUnit, this, &ThisClass::HandleCurrentUnitChanged);
}

void UActionHistoryPanel::HandleCurrentUnitChanged()
{
	UnitBindings.Reset();

	UUnitViewModel* CurrentUnit = Battle->GetCurrentUnit();
	ShownUnit = CurrentUnit && CurrentUnit->IsAlly() ? CurrentUnit : nullptr;
	if (!ShownUnit)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	UnitBindings.Bind(ShownUnit, UUnitViewModel::FFieldNotificationClassDescriptor::ActionHistory, this, &ThisClass::HandleHistoryChanged);
}

void UActionHistoryPanel::HandleHistoryChanged()
{
	const FActionHistoryView& History = ShownUnit->GetActionHistory();
	if (!History.bTracked)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	RewardSlot->SetupSlot(History.Reward, Style.RewardColor, false);

	SequenceSlots.HideAll();
	for (int32 i = 0; i < History.Sequence.Num(); ++i)
	{
		const FLinearColor& Color = i < History.Step ? Style.DoneColor : (i == History.Step ? Style.ExpectedColor : Style.PendingColor);
		SequenceSlots.Acquire<UActionHistorySlot>().SetupSlot(ResolveAction(History.Sequence[i]), Color, false);
	}

	if (History.bComplete || History.Sequence.IsEmpty())
	{
		NextActionSlot->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		NextActionSlot->SetupSlot(ResolveAction(History.Sequence[History.Step]), Style.ExpectedColor, false);
	}

	if (History.Previous.Action.IsValid())
	{
		ForbiddenActionSlot->SetupSlot(ResolveAction(History.Previous), Style.ForbiddenColor, true);
	}
	else
	{
		ForbiddenActionSlot->SetVisibility(ESlateVisibility::Collapsed);
	}

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

FActionHistoryDisplay UActionHistoryPanel::ResolveAction(const FActionHistoryEntry& Entry) const
{
	const TObjectPtr<UTexture2D>* Icon = Style.ActionIcons.Find(Entry.Action);
	checkf(Icon && *Icon, TEXT("HUD theme: action type '%s' has no icon (ActionHistory.ActionIcons)"), *Entry.Action.ToString());
	const FText* Name = Config.ActionNames.Find(Entry.Action);
	checkf(Name, TEXT("HUD visual: action type '%s' has no name (ActionHistoryConfig.ActionNames)"), *Entry.Action.ToString());

	FActionHistoryDisplay Display;
	Display.Icon = *Icon;
	Display.Name = *Name;
	Display.Description = Entry.Description;
	return Display;
}
