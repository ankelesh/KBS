#include "UI/Tactical/HUD/Panels/ActionHistoryPanel.h"
#include "UI/Tactical/HUD/Slots/ActionHistorySlot.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "Components/PanelWidget.h"

void UActionHistoryPanel::NativeConstruct()
{
	Super::NativeConstruct();
	checkf(SequenceSlotClass, TEXT("SequenceSlotClass not set in ActionHistoryPanel"));
}

void UActionHistoryPanel::NativeDestruct()
{
	BattleBindings.Reset();
	UnitBindings.Reset();
	Super::NativeDestruct();
}

void UActionHistoryPanel::Init(const FTacticalHudContext& Context)
{
	Style = Context.Visual->ActionHistory;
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

	for (int32 i = SequenceSlots.Num(); i < History.Sequence.Num(); ++i)
	{
		UActionHistorySlot* StepSlot = CreateWidget<UActionHistorySlot>(this, SequenceSlotClass);
		SequenceRow->AddChild(StepSlot);
		SequenceSlots.Add(StepSlot);
	}
	for (int32 i = 0; i < SequenceSlots.Num(); ++i)
	{
		if (!History.Sequence.IsValidIndex(i))
		{
			SequenceSlots[i]->SetVisibility(ESlateVisibility::Collapsed);
			continue;
		}
		const FLinearColor& Color = i < History.Step ? Style.DoneColor : (i == History.Step ? Style.ExpectedColor : Style.PendingColor);
		SequenceSlots[i]->SetupSlot(ResolveAction(History.Sequence[i]), Color, false);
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
	const FActionTypeDisplay* Type = Style.ActionTypes.Find(Entry.Action);
	checkf(Type && Type->Icon, TEXT("HUD visual: action type '%s' has no icon (ActionHistory.ActionTypes)"), *Entry.Action.ToString());

	FActionHistoryDisplay Display;
	Display.Icon = Type->Icon;
	Display.Name = Type->Name;
	Display.Description = Entry.Description;
	return Display;
}
