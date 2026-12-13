#include "UI/Picker/HUD/PickerHUD.h"
#include "UI/Picker/Panels/UnitRosterPanel.h"
#include "UI/Picker/Panels/TeamGridPanel.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "GameMechanics/Units/UnitDefinition.h"
#include "KbsGameInstance.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Audio/KbsAudioSubsystem.h"
#include "GameplayTypes/Tags/Audio/AudioTags.h"

#define LOCTEXT_NAMESPACE "PickerHUD"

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
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
	ActiveTeam = UBattleTeam::ReverseTeamSide(ActiveTeam);
	RefreshTeam();
}

void UPickerHUD::ToggleAIControlledTeam()
{
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
	AIControlledTeam = UBattleTeam::ReverseTeamSide(AIControlledTeam);
	RefreshAITeamLabel();
}

void UPickerHUD::TryStartBattle()
{
	UKbsAudioSubsystem::PlayUI(this, TAG_AUDIO_UI_CLICK);
	FTacticalBattleSetup Setup;
	Setup.AttackerUnits = AttackerFormation.BuildPlacements();
	Setup.DefenderUnits = DefenderFormation.BuildPlacements();
	Setup.AIControlledTeam = AIControlledTeam;
	Setup.ReturnLevelName = FName(UGameplayStatics::GetCurrentLevelName(this));
	if (!Setup.IsValid())
	{
		StatusLabel->SetText(LOCTEXT("BothTeamsNeeded", "Both teams need at least one unit"));
		return;
	}

	UKbsGameInstance* GI = GetWorld()->GetGameInstance<UKbsGameInstance>();
	checkf(GI, TEXT("PickerHUD: GameInstance is not UKbsGameInstance - set it in Project Settings"));
	GI->SetPendingBattle(Setup);

	UGameplayStatics::OpenLevel(this, TacticalLevelName);
}

void UPickerHUD::OnUnitDropped(UUnitDefinition* Definition, int32 Lane, int32 Rank)
{
	const bool bPlaced = GetFormation(ActiveTeam).TryPlace(Definition, Lane, Rank);
	StatusLabel->SetText(bPlaced ? FText::GetEmpty()
		: LOCTEXT("NoRoom", "No room: large units need both cells of a lane"));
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
	TArray<FText> Lines;
	Lines.Add(Definition->UnitName);
	Lines.Add(FText::Format(LOCTEXT("InfoHealth", "Health {0}"), Stats.Health.GetMaximum()));
	Lines.Add(FText::Format(LOCTEXT("InfoInitiative", "Initiative {0}"), Stats.Initiative.GetBase()));
	Lines.Add(FText::Format(LOCTEXT("InfoAccuracy", "Accuracy {0}"), Stats.Accuracy.GetBase()));
	Lines.Add(FText::Format(LOCTEXT("InfoSize", "Size {0}"), Definition->UnitSize));
	for (const FWeaponData& Weapon : Definition->DefaultWeapons)
	{
		if (!Weapon.Name.IsEmpty())
		{
			Lines.Add(FText::Format(LOCTEXT("InfoWeapon", "Weapon: {0}"), FText::FromString(Weapon.Name.ToString())));
		}
	}
	UnitInfoLabel->SetText(FText::Join(FText::FromString(TEXT("\n")), Lines));
}

void UPickerHUD::RefreshTeam()
{
	TeamGridPanel->RefreshFromFormation(GetFormation(ActiveTeam));
	ActiveTeamLabel->SetText(FText::Format(LOCTEXT("Editing", "Editing: {0}"), GetTeamSideDisplayName(ActiveTeam)));
}

void UPickerHUD::RefreshAITeamLabel()
{
	AITeamLabel->SetText(FText::Format(LOCTEXT("AIPlays", "AI plays: {0}"), GetTeamSideDisplayName(AIControlledTeam)));
}

#undef LOCTEXT_NAMESPACE
