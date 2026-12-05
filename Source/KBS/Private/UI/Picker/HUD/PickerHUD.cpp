#include "UI/Picker/HUD/PickerHUD.h"
#include "UI/Picker/Panels/UnitRosterPanel.h"
#include "UI/Picker/Panels/TeamGridPanel.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "KbsGameInstance.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	FString PickerTeamName(ETeamSide Side)
	{
		return Side == ETeamSide::Attacker ? TEXT("Attacker") : TEXT("Defender");
	}
}

void UPickerHUD::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	RosterPanel->OnUnitInfoRequested.BindUObject(this, &UPickerHUD::ShowUnitInfo);
	TeamGridPanel->OnUnitDropped.BindUObject(this, &UPickerHUD::OnUnitDropped);
	TeamGridPanel->OnSlotCleared.BindUObject(this, &UPickerHUD::OnSlotCleared);
	SwapTeamButton->OnClicked.AddDynamic(this, &UPickerHUD::SwapActiveTeam);
	AITeamButton->OnClicked.AddDynamic(this, &UPickerHUD::ToggleAIControlledTeam);
	StartBattleButton->OnClicked.AddDynamic(this, &UPickerHUD::TryStartBattle);

	StatusLabel->SetText(FText::GetEmpty());
	RefreshTeam();
	RefreshAITeamLabel();
}

void UPickerHUD::SwapActiveTeam()
{
	ActiveTeam = UBattleTeam::ReverseTeamSide(ActiveTeam);
	RefreshTeam();
}

void UPickerHUD::ToggleAIControlledTeam()
{
	AIControlledTeam = UBattleTeam::ReverseTeamSide(AIControlledTeam);
	RefreshAITeamLabel();
}

void UPickerHUD::TryStartBattle()
{
	FTacticalBattleSetup Setup;
	Setup.AttackerUnits = AttackerFormation.BuildPlacements();
	Setup.DefenderUnits = DefenderFormation.BuildPlacements();
	Setup.AIControlledTeam = AIControlledTeam;
	Setup.ReturnLevelName = FName(UGameplayStatics::GetCurrentLevelName(this));
	if (!Setup.IsValid())
	{
		StatusLabel->SetText(FText::FromString(TEXT("Both teams need at least one unit")));
		return;
	}

	UKbsGameInstance* GI = GetWorld()->GetGameInstance<UKbsGameInstance>();
	checkf(GI, TEXT("PickerHUD: GameInstance is not UKbsGameInstance - set it in Project Settings"));
	GI->SetPendingBattle(Setup);

	// UI-only input mode lives on the viewport and would survive the level change, blocking grid clicks
	GetOwningPlayer()->SetInputMode(FInputModeGameAndUI());
	UGameplayStatics::OpenLevel(this, TacticalLevelName);
}

void UPickerHUD::OnUnitDropped(UUnitDefinition* Definition, int32 Lane, int32 Rank)
{
	const bool bPlaced = GetFormation(ActiveTeam).TryPlace(Definition, Lane, Rank);
	StatusLabel->SetText(bPlaced ? FText::GetEmpty()
		: FText::FromString(TEXT("No room: large units need both cells of a lane")));
	RefreshTeam();
}

void UPickerHUD::OnSlotCleared(int32 Lane, int32 Rank)
{
	GetFormation(ActiveTeam).Remove(Lane, Rank);
	StatusLabel->SetText(FText::GetEmpty());
	RefreshTeam();
}

void UPickerHUD::ShowUnitInfo(UUnitDefinition* Definition)
{
	const FUnitCoreStats& Stats = Definition->BaseStatsTemplate;
	FString Info = FString::Printf(TEXT("%s\nHealth %d\nInitiative %d\nAccuracy %d\nSize %d"),
		*Definition->UnitName, Stats.Health.GetMaximum(), Stats.Initiative.GetBase(), Stats.Accuracy.GetBase(),
		Definition->UnitSize);
	for (const FWeaponData& Weapon : Definition->DefaultWeapons)
	{
		if (!Weapon.Name.IsEmpty())
		{
			Info += TEXT("\nWeapon: ") + Weapon.Name.ToString();
		}
	}
	UnitInfoLabel->SetText(FText::FromString(Info));
}

void UPickerHUD::RefreshTeam()
{
	TeamGridPanel->RefreshFromFormation(GetFormation(ActiveTeam));
	ActiveTeamLabel->SetText(FText::FromString(TEXT("Editing: ") + PickerTeamName(ActiveTeam)));
}

void UPickerHUD::RefreshAITeamLabel()
{
	AITeamLabel->SetText(FText::FromString(TEXT("AI plays: ") + PickerTeamName(AIControlledTeam)));
}
