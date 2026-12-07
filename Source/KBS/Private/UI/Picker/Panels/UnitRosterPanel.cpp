#include "UI/Picker/Panels/UnitRosterPanel.h"
#include "UI/Picker/Slots/UnitRosterSlot.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "Components/ScrollBox.h"
#include "Engine/AssetManager.h"

void UUnitRosterPanel::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	checkf(SlotClass, TEXT("UUnitRosterPanel: SlotClass not set in Blueprint defaults"));

	TArray<UUnitDefinition*> Definitions(UnitRoster);
	if (Definitions.IsEmpty())
	{
		Definitions = LoadAllDefinitions();
	}

	for (UUnitDefinition* Definition : Definitions)
	{
		UUnitRosterSlot* RosterSlot = CreateWidget<UUnitRosterSlot>(this, SlotClass);
		RosterSlot->SetDefinition(Definition);
		RosterSlot->OnRightClicked.BindWeakLambda(this, [this](UUnitDefinition* D) { OnUnitInfoRequested.ExecuteIfBound(D); });
		RosterScrollBox->AddChild(RosterSlot);
	}
}

TArray<UUnitDefinition*> UUnitRosterPanel::LoadAllDefinitions()
{
	UAssetManager& AssetManager = UAssetManager::Get();
	TArray<FPrimaryAssetId> Ids;
	AssetManager.GetPrimaryAssetIdList(FPrimaryAssetType("UnitDefinition"), Ids);

	TArray<UUnitDefinition*> Result;
	for (const FPrimaryAssetId& Id : Ids)
	{
		if (UUnitDefinition* Definition = Cast<UUnitDefinition>(AssetManager.GetPrimaryAssetPath(Id).TryLoad()))
		{
			Result.Add(Definition);
		}
	}
	Result.Sort([](const UUnitDefinition& A, const UUnitDefinition& B) { return A.UnitName.CompareTo(B.UnitName) < 0; });
	return Result;
}
