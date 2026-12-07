#include "UI/Tactical/HUD/Tables/TeamTable.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Tactical/HUD/Slots/UnitTeamSlot.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/SizeBox.h"

void UTeamTable::NativeConstruct()
{
	Super::NativeConstruct();

	checkf(SlotClass, TEXT("SlotClass not set in TeamTable"));

	for (UUniformGridPanel* Grid : {BaseGrid.Get(), SummonGrid.Get()})
	{
		Grid->SetMinDesiredSlotWidth(SlotSize.X);
		Grid->SetMinDesiredSlotHeight(SlotSize.Y);
		Grid->SetSlotPadding(SlotPadding);
	}
	ApplyFrameSizes();
}

void UTeamTable::NativeDestruct()
{
	Clear();
	Super::NativeDestruct();
}

void UTeamTable::SetStyle(const UHudVisualDefinition* InHudVisual)
{
	checkf(InHudVisual, TEXT("UTeamTable: HUD visual definition is null"));
	HudVisual = InHudVisual;
}

void UTeamTable::SetTeam(const TArray<TObjectPtr<UUnitViewModel>>& Units)
{
	checkf(HudVisual, TEXT("UTeamTable: SetStyle must precede SetTeam"));
	Clear();

	for (UUnitViewModel* Unit : Units)
	{
		AddSlot(Unit);
	}
	ApplyFrameSizes();
}

void UTeamTable::AddUnit(UUnitViewModel* Unit)
{
	AddSlot(Unit);
	ApplyFrameSizes();
}

void UTeamTable::Clear()
{
	BaseGrid->ClearChildren();
	SummonGrid->ClearChildren();
	Slots.Empty();
	ApplyFrameSizes();
}

void UTeamTable::AddSlot(UUnitViewModel* Unit)
{
	UUnitTeamSlot* TeamSlot = CreateWidget<UUnitTeamSlot>(this, SlotClass);
	TeamSlot->SetStyle(HudVisual);
	TeamSlot->SetViewModel(Unit);
	TeamSlot->OnDetailsRequested.AddUObject(this, &UTeamTable::HandleDetailsRequested);

	const int32 Index = Slots.Num();
	const bool bSummonRow = Index >= BaseSlotCount;
	const int32 GridIndex = bSummonRow ? Index - BaseSlotCount : Index;

	UUniformGridSlot* GridSlot = (bSummonRow ? SummonGrid : BaseGrid)->AddChildToUniformGrid(TeamSlot);
	GridSlot->SetRow(GridIndex / ColumnsPerRow);
	GridSlot->SetColumn(GridIndex % ColumnsPerRow);
	Slots.Add(TeamSlot);
}

void UTeamTable::HandleDetailsRequested(UUnitViewModel* Unit)
{
	OnDetailsRequested.Broadcast(Unit);
}

void UTeamTable::ApplyFrameSizes()
{
	const float FrameWidth = SlotSize.X * ColumnsPerRow;
	BaseFrame->SetWidthOverride(FrameWidth);
	BaseFrame->SetHeightOverride(SlotSize.Y * BaseRows);

	const int32 SummonRows = FMath::DivideAndRoundUp(FMath::Max(0, Slots.Num() - BaseSlotCount), ColumnsPerRow);
	SummonFrame->SetVisibility(SummonRows > 0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	SummonFrame->SetWidthOverride(FrameWidth);
	SummonFrame->SetHeightOverride(SlotSize.Y * FMath::Min(SummonRows, ExtraRows));
}
