#include "UI/Tactical/HUD/Slots/UnitTurnQueueSlot.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/UnitPortrait.h"
#include "UI/Tactical/ViewModels/TurnQueueViewModel.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UUnitTurnQueueSlot::NativeDestruct()
{
	Bindings.Reset();
	Super::NativeDestruct();
}

void UUnitTurnQueueSlot::SetStyle(const UHudVisualDefinition* InHudVisual)
{
	checkf(InHudVisual, TEXT("UUnitTurnQueueSlot: HUD visual definition is null"));
	HudVisual = InHudVisual;

	const FStatusIndicatorStyle& Status = HudVisual->StatusIndicators;
	checkf(Status.WaitingIcon, TEXT("UUnitTurnQueueSlot: waiting icon is not set in the HUD visual definition"));

	PortraitMaterial = UnitPortrait::Bind(Portrait, HudVisual, this);
	WaitingIcon->SetBrushFromTexture(Status.WaitingIcon);
	WaitingIcon->SetColorAndOpacity(Status.IconColor);
	InitiativeLabel->SetColorAndOpacity(FSlateColor(Status.FlankDelayColor));
}

void UUnitTurnQueueSlot::SetEntry(const FTurnQueueEntry& Entry, const bool bIsCurrentUnit)
{
	checkf(HudVisual, TEXT("UUnitTurnQueueSlot: SetStyle must precede SetEntry"));
	if (!Entry.Unit)
	{
		Clear();
		return;
	}

	Bindings.Reset();
	Unit = Entry.Unit;

	// A negative initiative marks a waiting unit: the wait icon takes the place of the number
	const bool bWaiting = Entry.Initiative < 0;
	InitiativeLabel->SetText(FText::AsNumber(Entry.Initiative));
	InitiativeLabel->SetVisibility(bWaiting ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	WaitingIcon->SetVisibility(bWaiting ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	const FTurnQueueStyle& Queue = HudVisual->TurnQueue;
	Frame->SetColorAndOpacity(bIsCurrentUnit ? Queue.CurrentUnitFrameColor : (Unit->IsAlly() ? Queue.AllyFrameColor : Queue.EnemyFrameColor));

	using FFields = UUnitViewModel::FFieldNotificationClassDescriptor;
	Bindings.Bind(Unit, FFields::Portrait, this, &ThisClass::HandlePortraitChanged);
	Bindings.Bind(Unit, FFields::ActState, this, &ThisClass::HandleActStateChanged);

	SetVisibility(ESlateVisibility::Visible);
}

void UUnitTurnQueueSlot::Clear()
{
	Bindings.Reset();
	Unit = nullptr;
	SetVisibility(ESlateVisibility::Collapsed);
}

FReply UUnitTurnQueueSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (Unit && InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton))
	{
		OnDetailsRequested.Broadcast(Unit);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UUnitTurnQueueSlot::HandlePortraitChanged()
{
	UnitPortrait::Apply(Portrait, PortraitMaterial, Unit->GetPortrait());
}

void UUnitTurnQueueSlot::HandleActStateChanged()
{
	ActSemaphore->SetColorAndOpacity(HudVisual->Medallion.ActColor(Unit->GetActState()));
}
