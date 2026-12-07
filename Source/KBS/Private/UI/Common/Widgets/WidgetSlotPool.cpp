#include "UI/Common/Widgets/WidgetSlotPool.h"
#include "Components/PanelWidget.h"

void FWidgetSlotPool::Init(UUserWidget& InOwner, const TSubclassOf<UUserWidget> InSlotClass, UPanelWidget& InContainer,
	FOnSlotCreated InOnCreated, FOnSlotHidden InOnHidden)
{
	checkf(InSlotClass, TEXT("FWidgetSlotPool: slot class of %s is not set in the Blueprint"), *InOwner.GetClass()->GetName());
	checkf(Slots.IsEmpty(), TEXT("FWidgetSlotPool: Init on a pool that was not released (%s)"), *InOwner.GetClass()->GetName());
	Owner = &InOwner;
	SlotClass = InSlotClass;
	Container = &InContainer;
	OnCreated = MoveTemp(InOnCreated);
	OnHidden = MoveTemp(InOnHidden);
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
		UUserWidget& Slot = *Slots[Index];
		if (OnHidden)
		{
			OnHidden(Slot);
		}
		Slot.SetVisibility(ESlateVisibility::Collapsed);
	}
	NumShown = 0;
}

void FWidgetSlotPool::Release()
{
	HideAll();
	for (UUserWidget* Slot : Slots)
	{
		Slot->RemoveFromParent();
	}
	Slots.Reset();
	Owner = nullptr;
	SlotClass = nullptr;
	Container = nullptr;
	OnCreated = nullptr;
	OnHidden = nullptr;
}
