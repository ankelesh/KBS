#include "UI/Picker/Slots/TeamUnitSlot.h"
#include "UI/Picker/Panels/TeamGridPanel.h"
#include "UI/Picker/DragDrop/UnitDragDropOperation.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

void UTeamUnitSlot::Setup(int32 InLane, int32 InRank, UTeamGridPanel* InParent)
{
	Lane = InLane;
	Rank = InRank;
	ParentPanel = InParent;
	SetEmpty();
}

void UTeamUnitSlot::SetOccupied(const UUnitDefinition* Definition, bool bIsExtension)
{
	const FText& Name = Definition->UnitName;
	UnitNameLabel->SetText(bIsExtension
		? FText::Format(NSLOCTEXT("TeamUnitSlot", "Extension", "({0})"), Name)
		: Name);
	SetRestingColor(bIsExtension ? ExtensionColor : OccupiedColor);
}

void UTeamUnitSlot::SetEmpty()
{
	UnitNameLabel->SetText(FText::GetEmpty());
	SetRestingColor(EmptyColor);
}

void UTeamUnitSlot::SetRestingColor(const FLinearColor& Color)
{
	RestingColor = Color;
	SlotBackground->SetColorAndOpacity(Color);
}

bool UTeamUnitSlot::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	const UUnitDragDropOperation* UnitOp = Cast<UUnitDragDropOperation>(InOperation);
	if (!UnitOp || !ParentPanel.IsValid()) return false;
	SlotBackground->SetColorAndOpacity(RestingColor);
	ParentPanel->NotifyDrop(UnitOp->Definition, Lane, Rank);
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_DRAG_DROP);
	return true;
}

void UTeamUnitSlot::NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	if (Cast<UUnitDragDropOperation>(InOperation))
	{
		SlotBackground->SetColorAndOpacity(DragHoverColor);
	}
}

void UTeamUnitSlot::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	SlotBackground->SetColorAndOpacity(RestingColor);
}

FReply UTeamUnitSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::RightMouseButton && ParentPanel.IsValid())
	{
		UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
		ParentPanel->NotifyClear(Lane, Rank);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
