#include "UI/Tactical/HUD/Panels/TurnQueuePanel.h"
#include "UI/Tactical/HUD/Slots/UnitTurnQueueSlot.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "UI/Tactical/HUD/Labels/TurnCounterLabel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/TurnQueueViewModel.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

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
	Theme = Context.Theme;
	TurnQueue = Context.ViewModels->GetTurnQueue();

	TurnCounter->SetStyle(Theme, Context.Visual);
	TurnCounter->SetViewModel(Context.ViewModels->GetBattle());
	SetCollapsed(Context.Visual->TurnQueueConfig.bCollapsedByDefault);

	CurrentUnitContainer->ClearChildren();
	CurrentUnitSlot = CreateSlot(CurrentUnitContainer);

	QueueContainer->ClearChildren();
	QueueSlots.Reset(MAX_QUEUE_SLOTS);
	for (int32 i = 0; i < MAX_QUEUE_SLOTS; ++i)
	{
		QueueSlots.Add(CreateSlot(QueueContainer));
	}

	Bindings.Reset();
	Bindings.Bind(TurnQueue, UTurnQueueViewModel::FFieldNotificationClassDescriptor::Queue, this, &ThisClass::HandleQueueChanged);
}

UUnitTurnQueueSlot* UTurnQueuePanel::CreateSlot(UPanelWidget* Container)
{
	UUnitTurnQueueSlot* QueueSlot = CreateWidget<UUnitTurnQueueSlot>(this, UnitTurnQueueSlotClass);
	QueueSlot->SetStyle(Theme);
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
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
	SetCollapsed(!bCollapsed);
}

void UTurnQueuePanel::SetCollapsed(const bool bInCollapsed)
{
	bCollapsed = bInCollapsed;
	Content->SetVisibility(bCollapsed ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	TurnCounter->SetCollapsed(bCollapsed);
}

void UTurnQueuePanel::HandleQueueChanged()
{
	const FTurnQueueView& Queue = TurnQueue->GetQueue();
	CurrentUnitSlot->SetEntry(Queue.Current, true);

	const TArray<FTurnQueueEntry>& Upcoming = Queue.Upcoming;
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
