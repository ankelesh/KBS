#include "UI/Tactical/HUD/Panels/TurnQueuePanel.h"
#include "UI/Tactical/HUD/Slots/UnitTurnQueueSlot.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "UI/Tactical/HUD/Labels/TurnCounterLabel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/TurnQueueViewModel.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Common/HUD/HudVisualDefinition.h"

void UTurnQueuePanel::NativeConstruct()
{
	Super::NativeConstruct();
	checkf(UnitTurnQueueSlotClass, TEXT("UnitTurnQueueSlotClass not set in TurnQueuePanel"));
	TurnCounter->OnToggleClicked.AddDynamic(this, &UTurnQueuePanel::OnToggleClicked);
}

void UTurnQueuePanel::NativeDestruct()
{
	Bindings.Reset();
	TurnCounter->OnToggleClicked.RemoveDynamic(this, &UTurnQueuePanel::OnToggleClicked);
	Super::NativeDestruct();
}

void UTurnQueuePanel::Init(const FTacticalHudContext& Context)
{
	HudVisual = Context.Visual;
	TurnQueue = Context.ViewModels->GetTurnQueue();

	TurnCounter->SetStyle(HudVisual);
	TurnCounter->SetViewModel(Context.ViewModels->GetBattle());
	SetCollapsed(HudVisual->TurnQueue.bCollapsedByDefault);

	CurrentUnitContainer->ClearChildren();
	CurrentUnitSlot = CreateSlot(CurrentUnitContainer);

	QueueContainer->ClearChildren();
	QueueSlots.Reset(MAX_QUEUE_SLOTS);
	for (int32 i = 0; i < MAX_QUEUE_SLOTS; ++i)
	{
		QueueSlots.Add(CreateSlot(QueueContainer));
	}

	using FFields = UTurnQueueViewModel::FFieldNotificationClassDescriptor;
	Bindings.Reset();
	Bindings.Bind(TurnQueue, FFields::Current, this, &ThisClass::HandleCurrentChanged);
	Bindings.Bind(TurnQueue, FFields::Upcoming, this, &ThisClass::HandleUpcomingChanged);
}

UUnitTurnQueueSlot* UTurnQueuePanel::CreateSlot(UPanelWidget* Container)
{
	UUnitTurnQueueSlot* QueueSlot = CreateWidget<UUnitTurnQueueSlot>(this, UnitTurnQueueSlotClass);
	QueueSlot->SetStyle(HudVisual);
	Container->AddChild(QueueSlot);
	QueueSlot->OnDetailsRequested.AddUObject(this, &UTurnQueuePanel::HandleDetailsRequested);
	QueueSlot->Clear();
	return QueueSlot;
}

void UTurnQueuePanel::HandleDetailsRequested(UUnitViewModel* Unit)
{
	OnUnitDetailsRequested.Broadcast(Unit);
}

void UTurnQueuePanel::OnToggleClicked()
{
	SetCollapsed(!bCollapsed);
}

void UTurnQueuePanel::SetCollapsed(const bool bInCollapsed)
{
	bCollapsed = bInCollapsed;
	Content->SetVisibility(bCollapsed ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	TurnCounter->SetCollapsed(bCollapsed);
}

void UTurnQueuePanel::HandleCurrentChanged()
{
	CurrentUnitSlot->SetEntry(TurnQueue->GetCurrent(), true);
}

void UTurnQueuePanel::HandleUpcomingChanged()
{
	const TArray<FTurnQueueEntry>& Upcoming = TurnQueue->GetUpcoming();
	for (int32 i = 0; i < MAX_QUEUE_SLOTS; ++i)
	{
		if (Upcoming.IsValidIndex(i))
		{
			QueueSlots[i]->SetEntry(Upcoming[i], false);
		}
		else
		{
			QueueSlots[i]->Clear();
		}
	}

	const int32 Hidden = Upcoming.Num() - MAX_QUEUE_SLOTS;
	OverflowText->SetText(FText::FromString(FString::Printf(TEXT("+%d"), Hidden)));
	OverflowText->SetVisibility(Hidden > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}
