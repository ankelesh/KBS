#include "UI/Tactical/HUD/Panels/TeamPanel.h"
#include "UI/Tactical/HUD/Tables/TeamTable.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "GameMechanics/Units/Unit.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Tactical/Controller/TacticalGameController.h"
#include "UI/Tactical/HUD/TacticalHUD.h"
#include "Components/WidgetSwitcher.h"
#include "Components/CheckBox.h"
#include "Components/TextBlock.h"

void UTeamPanel::NativeConstruct()
{
	Super::NativeConstruct();
	checkf(TeamTableClass, TEXT("TeamTableClass not set in TeamPanel"));

	const ATacticalGameController* Controller = Cast<ATacticalGameController>(GetOwningPlayer());
	checkf(Controller, TEXT("UTeamPanel: owner is not a TacticalGameController"));
	HudVisual = Controller->GetTacticalHUD()->GetHudVisual();

	GridSubsystem = GetWorld()->GetSubsystem<UTacGridSubsystem>();
	checkf(GridSubsystem, TEXT("TacGridSubsystem not found"));

	TurnSubsystem = GetWorld()->GetSubsystem<UTacTurnSubsystem>();
	checkf(TurnSubsystem, TEXT("TacTurnSubsystem not found"));

	AttackerTeam = GridSubsystem->GetAttackerTeam();
	DefenderTeam = GridSubsystem->GetDefenderTeam();

	AttackerTable = CreateWidget<UTeamTable>(this, TeamTableClass);
	TeamSwitcher->AddChild(AttackerTable);
	AttackerTable->SetStyle(HudVisual);
	AttackerTable->SetTeam(AttackerTeam);

	DefenderTable = CreateWidget<UTeamTable>(this, TeamTableClass);
	TeamSwitcher->AddChild(DefenderTable);
	DefenderTable->SetStyle(HudVisual);
	DefenderTable->SetTeam(DefenderTeam);

	AllyNameText->SetText(HudVisual->TeamPanel.AllyTeamName);
	EnemyNameText->SetText(HudVisual->TeamPanel.EnemyTeamName);
	AllyToggle->OnCheckStateChanged.AddDynamic(this, &UTeamPanel::OnAllyToggled);
	EnemyToggle->OnCheckStateChanged.AddDynamic(this, &UTeamPanel::OnEnemyToggled);
	TurnSubsystem->OnTurnStart.AddDynamic(this, &UTeamPanel::OnTurnStarted);

	if (AUnit* CurrentUnit = TurnSubsystem->GetCurrentUnit())
	{
		ShowTeam(CurrentUnit->GetTeamSide());
	}
	else
	{
		ShowTeam(GridSubsystem->GetPlayerTeam()->GetTeamSide());
	}
}

void UTeamPanel::NativeDestruct()
{
	TurnSubsystem->OnTurnStart.RemoveDynamic(this, &UTeamPanel::OnTurnStarted);
	EnemyToggle->OnCheckStateChanged.RemoveDynamic(this, &UTeamPanel::OnEnemyToggled);
	AllyToggle->OnCheckStateChanged.RemoveDynamic(this, &UTeamPanel::OnAllyToggled);

	Super::NativeDestruct();
}

void UTeamPanel::Clear()
{
	AttackerTable->Clear();
	DefenderTable->Clear();
}

void UTeamPanel::ShowPlayerTeam()
{
	ShowTeam(GridSubsystem->GetPlayerTeam()->GetTeamSide());
}

void UTeamPanel::ShowAITeam()
{
	ShowTeam(GetAITeam()->GetTeamSide());
}

void UTeamPanel::ShowAttackerTeam()
{
	ShowTeam(ETeamSide::Attacker);
}

void UTeamPanel::ShowDefenderTeam()
{
	ShowTeam(ETeamSide::Defender);
}

void UTeamPanel::ShowTeam(ETeamSide Side)
{
	DisplayedTeamSide = Side;
	TeamSwitcher->SetActiveWidgetIndex(static_cast<int32>(Side));

	const bool bEnemyShown = Side != GridSubsystem->GetPlayerTeam()->GetTeamSide();
	EnemyToggle->SetIsChecked(bEnemyShown);
	AllyToggle->SetIsChecked(!bEnemyShown);
	BP_OnTeamSwapped(Side);
}

// A click on the already active button must not leave both unchecked, so the state is always re-applied
void UTeamPanel::OnEnemyToggled(bool bChecked)
{
	ShowTeam(GetAITeam()->GetTeamSide());
}

void UTeamPanel::OnAllyToggled(bool bChecked)
{
	ShowTeam(GridSubsystem->GetPlayerTeam()->GetTeamSide());
}

void UTeamPanel::OnTurnStarted(AUnit* Unit)
{
	ShowTeam(UBattleTeam::ReverseTeamSide(Unit->GetTeamSide()));
}

UBattleTeam* UTeamPanel::GetAITeam() const
{
	ETeamSide PlayerSide = GridSubsystem->GetPlayerTeam()->GetTeamSide();
	return (PlayerSide == ETeamSide::Attacker) ? DefenderTeam.Get() : AttackerTeam.Get();
}
