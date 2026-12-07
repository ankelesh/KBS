#include "UI/Common/Widgets/WidgetSlotPool.h"
#include "Components/PanelWidget.h"

void FWidgetSlotPool::Init(UUserWidget& InOwner, const TSubclassOf<UUserWidget> InSlotClass, UPanelWidget& InContainer,
	FOnSlotCreated InOnCreated)
{
	checkf(InSlotClass, TEXT("FWidgetSlotPool: slot class of %s is not set in the Blueprint"), *InOwner.GetClass()->GetName());
	checkf(Slots.IsEmpty(), TEXT("FWidgetSlotPool: Init on a pool that was not released (%s)"), *InOwner.GetClass()->GetName());
	Owner = &InOwner;
	SlotClass = InSlotClass;
	Container = &InContainer;
	OnCreated = MoveTemp(InOnCreated);
	NumShown = 0;
}

void FWidgetSlotPool::Prefill(const int32 Count)
{
	while (Slots.Num() < Count)
	{
		CreateSlot();
	}
}

UUserWidget* FWidgetSlotPool::AcquireWidget()
{
	UUserWidget* Slot = NumShown < Slots.Num() ? Slots[NumShown].Get() : CreateSlot();
	++NumShown;
	Slot->SetVisibility(ESlateVisibility::Visible);
	return Slot;
}

UUserWidget* FWidgetSlotPool::CreateSlot()
{
	checkf(Owner, TEXT("FWidgetSlotPool: used before Init"));
	UUserWidget* Slot = CreateWidget<UUserWidget>(Owner, SlotClass);
	Slot->SetVisibility(ESlateVisibility::Collapsed);
	Container->AddChild(Slot);
	const int32 Index = Slots.Add(Slot);
	if (OnCreated)
	{
		OnCreated(*Slot, Index);
	}
	return Slot;
}

void FWidgetSlotPool::HideAll()
{
	for (int32 Index = 0; Index < NumShown; ++Index)
	{
		Slots[Index]->SetVisibility(ESlateVisibility::Collapsed);
	}
	NumShown = 0;
}

void FWidgetSlotPool::Release()
{
	for (UUserWidget* Slot : Slots)
	{
		Slot->RemoveFromParent();
	}
	Slots.Reset();
	OnCreated = nullptr;
	NumShown = 0;
}
