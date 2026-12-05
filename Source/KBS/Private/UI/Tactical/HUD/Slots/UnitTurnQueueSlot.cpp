#include "UI/Tactical/HUD/Slots/UnitTurnQueueSlot.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "GameMechanics/Units/Components/Config/UnitVisualDefinition.h"

void UUnitTurnQueueSlot::SetupSlot(AUnit* Unit, int32 RolledInitiative, bool bIsCurrentUnit)
{
	checkf(Unit, TEXT("UUnitTurnQueueSlot::SetupSlot - Unit is null"));

	TrackedUnit = Unit;
	UUnitDefinition* UnitDef = Unit->GetUnitDefinition();

	// Set unit name
	if (UnitName)
	{
		FString Name = UnitDef ? UnitDef->UnitName : TEXT("Unknown");
		UnitName->SetText(FText::FromString(Name));
		UnitName->SetVisibility(ESlateVisibility::Visible);
	}

	// Set initiative label
	if (InitiativeLabel)
	{
		FString InitiativeText = FString::Printf(TEXT("%d"), RolledInitiative);
		InitiativeLabel->SetText(FText::FromString(InitiativeText));
		InitiativeLabel->SetVisibility(ESlateVisibility::Visible);
	}

	// Set portrait
	UUnitVisualDefinition* VisualDef = Unit->GetActiveVisualDefinition();
	if (Portrait && VisualDef && VisualDef->Portrait)
	{
		Portrait->SetBrushFromTexture(VisualDef->Portrait);
		Portrait->SetVisibility(ESlateVisibility::Visible);
	}

	// Make border visible
	if (SlotBorder)
	{
		SlotBorder->SetVisibility(ESlateVisibility::Visible);
		UpdateFrameColor(bIsCurrentUnit);
	}

	// Call BP hook for custom styling
	BP_OnSetupSlot(Unit, RolledInitiative, bIsCurrentUnit);
}

void UUnitTurnQueueSlot::UpdateFrameColor(bool bIsCurrentUnit)
{
	const FLinearColor& TeamColor = TrackedUnit->GetTeamSide() == ETeamSide::Defender
		? DefenderFrameColor
		: AttackerFrameColor;

	SlotBorder->SetBrushColor(bIsCurrentUnit ? CurrentUnitFrameColor : TeamColor);
}

void UUnitTurnQueueSlot::Clear()
{
	// Clear text elements
	if (UnitName)
	{
		UnitName->SetText(FText::GetEmpty());
		UnitName->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (InitiativeLabel)
	{
		InitiativeLabel->SetText(FText::GetEmpty());
		InitiativeLabel->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Clear portrait
	if (Portrait)
	{
		Portrait->SetBrushFromTexture(nullptr);
		Portrait->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Hide border
	if (SlotBorder)
	{
		SlotBorder->SetVisibility(ESlateVisibility::Collapsed);
	}

	// Call BP hook
	BP_OnClear();
}

void UUnitTurnQueueSlot::Clean()
{
	// Clear visual data
	Clear();

	// Unbind unit reference
	TrackedUnit = nullptr;

	// Call BP hook
	BP_OnClean();
}

FReply UUnitTurnQueueSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Handle right-click to emit details request
	if (InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton) && TrackedUnit)
	{
		OnDetailsRequested.Broadcast(TrackedUnit);
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
