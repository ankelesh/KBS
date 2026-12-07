#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WidgetSlotPool.generated.h"

class UPanelWidget;

// Slot widgets of one container, created on demand and reused.
// A fill is HideAll, then one Acquire per item; unused slots stay in the container collapsed until Release.
// Slot N is always the Nth child added, so per-index layout (grid cells) can be set once in OnCreated.
USTRUCT()
struct KBS_API FWidgetSlotPool
{
	GENERATED_BODY()

	// Runs once per created slot (style, delegates, layout); Index is the slot's position in the pool
	using FOnSlotCreated = TFunction<void(UUserWidget& Slot, int32 Index)>;

	// Call from NativeConstruct, paired with Release in NativeDestruct
	void Init(UUserWidget& InOwner, TSubclassOf<UUserWidget> InSlotClass, UPanelWidget& InContainer,
		FOnSlotCreated InOnCreated = nullptr);

	// Creates collapsed slots up front
	void Prefill(int32 Count);

	// Next free slot, made Visible; the pool grows when every slot is shown
	template <typename TSlot>
	TSlot& Acquire()
	{
		return *CastChecked<TSlot>(AcquireWidget());
	}

	template <typename TSlot, typename FFunc>
	void ForEachShown(FFunc&& Func) const
	{
		for (int32 Index = 0; Index < NumShown; ++Index)
		{
			Func(*CastChecked<TSlot>(Slots[Index]));
		}
	}

	void HideAll();

	// Removes every slot from the container
	void Release();

private:
	UUserWidget* AcquireWidget();
	UUserWidget* CreateSlot();

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> Owner = nullptr;

	UPROPERTY(Transient)
	TSubclassOf<UUserWidget> SlotClass;

	UPROPERTY(Transient)
	TObjectPtr<UPanelWidget> Container = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UUserWidget>> Slots;

	FOnSlotCreated OnCreated;
	int32 NumShown = 0;
};
