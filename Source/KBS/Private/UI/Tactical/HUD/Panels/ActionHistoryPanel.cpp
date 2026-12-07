#include "UI/Tactical/HUD/Panels/ActionHistoryPanel.h"
#include "UI/Tactical/HUD/Slots/ActionHistorySlot.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/Components/UnitActionHistoryComponent.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "UI/Tactical/Controller/TacticalGameController.h"
#include "UI/Tactical/HUD/TacticalHUD.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "Components/PanelWidget.h"

void UActionHistoryPanel::NativeConstruct()
{
	Super::NativeConstruct();
	checkf(SequenceSlotClass, TEXT("SequenceSlotClass not set in ActionHistoryPanel"));

	ATacticalGameController* Controller = Cast<ATacticalGameController>(GetOwningPlayer());
	checkf(Controller, TEXT("TacticalGameController not found in ActionHistoryPanel"));
	Style = Controller->GetTacticalHUD()->GetHudVisual()->ActionHistory;

	TurnSubsystem = GetWorld()->GetSubsystem<UTacTurnSubsystem>();
	checkf(TurnSubsystem, TEXT("TacTurnSubsystem not found in ActionHistoryPanel"));
	GridSubsystem = GetWorld()->GetSubsystem<UTacGridSubsystem>();
	checkf(GridSubsystem, TEXT("TacGridSubsystem not found in ActionHistoryPanel"));

	Clear();
	TurnSubsystem->OnTurnStart.AddDynamic(this, &UActionHistoryPanel::OnTurnStarted);
	if (AUnit* Unit = TurnSubsystem->GetCurrentUnit())
	{
		SetupForUnit(Unit);
	}
}

void UActionHistoryPanel::NativeDestruct()
{
	UnbindFromHistory();
	TurnSubsystem->OnTurnStart.RemoveDynamic(this, &UActionHistoryPanel::OnTurnStarted);
	Super::NativeDestruct();
}

void UActionHistoryPanel::OnTurnStarted(AUnit* Unit)
{
	SetupForUnit(Unit);
}

void UActionHistoryPanel::SetupForUnit(AUnit* Unit)
{
	Clear();
	if (!Unit || Unit->GetTeamSide() != GridSubsystem->GetPlayerTeam()->GetTeamSide())
		return;

	History = Unit->FindComponentByClass<UUnitActionHistoryComponent>();
	if (!History)
		return;

	History->OnHistoryChanged.AddDynamic(this, &UActionHistoryPanel::Refresh);

	const FActionHistoryDisplay& Reward = History->GetSequenceReward();
	RewardSlot->SetupSlot(Reward, Style.RewardColor, false);

	for (int32 i = SequenceSlots.Num(); i < History->GetSequence().Num(); ++i)
	{
		UActionHistorySlot* StepSlot = CreateWidget<UActionHistorySlot>(this, SequenceSlotClass);
		checkf(StepSlot, TEXT("Failed to create sequence slot %d"), i);
		SequenceRow->AddChild(StepSlot);
		SequenceSlots.Add(StepSlot);
	}

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Refresh();
}

void UActionHistoryPanel::Clear()
{
	UnbindFromHistory();
	History = nullptr;
	for (UActionHistorySlot* StepSlot : SequenceSlots)
	{
		StepSlot->SetVisibility(ESlateVisibility::Collapsed);
	}
	SetVisibility(ESlateVisibility::Collapsed);
}

void UActionHistoryPanel::UnbindFromHistory()
{
	if (History)
	{
		History->OnHistoryChanged.RemoveDynamic(this, &UActionHistoryPanel::Refresh);
	}
}

void UActionHistoryPanel::Refresh()
{
	const TArray<FGameplayTag>& Sequence = History->GetSequence();
	const int32 Step = History->GetSequenceStep();
	const bool bComplete = History->IsSequenceComplete();

	for (int32 i = 0; i < Sequence.Num(); ++i)
	{
		const FLinearColor& Color = i < Step ? Style.DoneColor : (i == Step ? Style.ExpectedColor : Style.PendingColor);
		SequenceSlots[i]->SetupSlot(History->GetActionDisplay(Sequence[i]), Color, false);
	}

	if (bComplete || Sequence.IsEmpty())
	{
		NextActionSlot->SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		NextActionSlot->SetupSlot(History->GetActionDisplay(Sequence[Step]), Style.ExpectedColor, false);
	}

	const FGameplayTag& Previous = History->GetPreviousAction();
	if (Previous.IsValid())
	{
		ForbiddenActionSlot->SetupSlot(History->GetActionDisplay(Previous), Style.ForbiddenColor, true);
	}
	else
	{
		ForbiddenActionSlot->SetVisibility(ESlateVisibility::Collapsed);
	}
}
