#include "UI/Picker/Slots/UnitRosterSlot.h"
#include "UI/Picker/DragDrop/UnitDragDropOperation.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "Components/TextBlock.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

void UUnitRosterSlot::SetDefinition(UUnitDefinition* InDefinition)
{
	checkf(InDefinition, TEXT("UUnitRosterSlot: null definition"));
	Definition = InDefinition;
	const FText& Name = Definition->UnitName;
	UnitNameLabel->SetText(Definition->UnitSize > 1
		? FText::Format(NSLOCTEXT("UnitRosterSlot", "Large", "{0}  [large]"), Name)
		: Name);
}

FReply UUnitRosterSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton)
	{
		UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
		OnRightClicked.ExecuteIfBound(Definition);
		return FReply::Handled();
	}
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		return FReply::Handled().DetectDrag(TakeWidget(), EKeys::LeftMouseButton);
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UUnitRosterSlot::NativeOnDragDetected(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent, UDragDropOperation*& OutOperation)
{
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_DRAG_PICK);
	// A copy: using this widget itself as the visual would pull it out of the roster
	UUnitRosterSlot* Visual = CreateWidget<UUnitRosterSlot>(GetOwningPlayer(), GetClass());
	Visual->SetDefinition(Definition);

	UUnitDragDropOperation* Operation = NewObject<UUnitDragDropOperation>(this);
	Operation->Definition = Definition;
	Operation->DefaultDragVisual = Visual;
	OutOperation = Operation;
}
