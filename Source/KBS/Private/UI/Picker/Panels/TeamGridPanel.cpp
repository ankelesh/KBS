#include "UI/Picker/Panels/TeamGridPanel.h"
#include "UI/Picker/Slots/TeamUnitSlot.h"
#include "GameplayTypes/TeamFormation.h"
#include "Components/GridPanel.h"
#include "Components/GridSlot.h"

void UTeamGridPanel::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	checkf(SlotClass, TEXT("UTeamGridPanel: SlotClass not set in Blueprint defaults"));

	for (int32 Rank = 0; Rank < FBattleUnitPlacement::Ranks; ++Rank)
	{
		for (int32 Lane = 0; Lane < FBattleUnitPlacement::Lanes; ++Lane)
		{
			UTeamUnitSlot* UnitSlot = CreateWidget<UTeamUnitSlot>(this, SlotClass);
			SlotGrid->AddChildToGrid(UnitSlot, Rank, Lane)->SetPadding(FMargin(4.f));
			UnitSlot->Setup(Lane, Rank, this);
			CreatedSlots.Add(UnitSlot);
		}
	}
}

void UTeamGridPanel::RefreshFromFormation(const FTeamFormation& Formation)
{
	for (int32 Rank = 0; Rank < FBattleUnitPlacement::Ranks; ++Rank)
	{
		for (int32 Lane = 0; Lane < FBattleUnitPlacement::Lanes; ++Lane)
		{
			UTeamUnitSlot* UnitSlot = CreatedSlots[Rank * FBattleUnitPlacement::Lanes + Lane];
			if (const UUnitDefinition* Unit = Formation.GetUnit(Lane, Rank))
			{
				UnitSlot->SetOccupied(Unit, Rank != FBattleUnitPlacement::FrontRank && Formation.IsLaneSpanned(Lane));
			}
			else
			{
				UnitSlot->SetEmpty();
			}
		}
	}
}

void UTeamGridPanel::NotifyDrop(UUnitDefinition* Definition, int32 Lane, int32 Rank)
{
	OnUnitDropped.ExecuteIfBound(Definition, Lane, Rank);
}

void UTeamGridPanel::NotifyClear(int32 Lane, int32 Rank)
{
	OnSlotCleared.ExecuteIfBound(Lane, Rank);
}
