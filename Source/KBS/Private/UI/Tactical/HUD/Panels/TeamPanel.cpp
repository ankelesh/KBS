#include "UI/Tactical/HUD/Panels/TeamPanel.h"
#include "UI/Tactical/HUD/Tables/TeamTable.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/ViewModels/UnitViewModel.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "Components/Border.h"
#include "Components/WidgetSwitcher.h"
#include "Components/CheckBox.h"
#include "Components/TextBlock.h"

namespace
{
	ETeamSide OpposingSide(const ETeamSide Side)
	{
		return Side == ETeamSide::Attacker ? ETeamSide::Defender : ETeamSide::Attacker;
	}
}

void UTeamPanel::NativeConstruct()
{
	Super::NativeConstruct();
	checkf(TeamTableClass, TEXT("TeamTableClass not set in TeamPanel"));

	AllyToggle->OnCheckStateChanged.AddDynamic(this, &UTeamPanel::OnAllyToggled);
	EnemyToggle->OnCheckStateChanged.AddDynamic(this, &UTeamPanel::OnEnemyToggled);
}

void UTeamPanel::NativeDestruct()
{
	Bindings.Reset();
	if (ViewModels)
	{
		ViewModels->OnUnitAdded.Remove(UnitAddedHandle);
	}
	EnemyToggle->OnCheckStateChanged.RemoveDynamic(this, &UTeamPanel::OnEnemyToggled);
	AllyToggle->OnCheckStateChanged.RemoveDynamic(this, &UTeamPanel::OnAllyToggled);

	Super::NativeDestruct();
}

void UTeamPanel::Init(const FTacticalHudContext& Context)
{
	HudVisual = Context.Visual;
	ViewModels = Context.ViewModels;
	Battle = ViewModels->GetBattle();

	PanelBackground->SetBrush(HudVisual->TeamPanel.FrameBrush);
	for (UCheckBox* Toggle : {EnemyToggle.Get(), AllyToggle.Get()})
	{
		FCheckBoxStyle TabStyle = Toggle->GetWidgetStyle();
		const FSlateBrush& Tab = HudVisual->TeamPanel.TabBrush;
		const FSlateBrush& Checked = HudVisual->TeamPanel.TabCheckedBrush;
		TabStyle.SetUncheckedImage(Tab).SetUncheckedHoveredImage(Tab).SetUncheckedPressedImage(Tab)
			.SetCheckedImage(Checked).SetCheckedHoveredImage(Checked).SetCheckedPressedImage(Checked);
		Toggle->SetWidgetStyle(TabStyle);
	}

	HudVisual->PanelText.ApplyTo(*AllyNameText);
	HudVisual->PanelText.ApplyTo(*EnemyNameText);
	AllyNameText->SetText(HudVisual->TeamPanel.AllyTeamName);
	EnemyNameText->SetText(HudVisual->TeamPanel.EnemyTeamName);

	// Switcher index is the team side
	TeamSwitcher->ClearChildren();
	AttackerTable = CreateTable(ETeamSide::Attacker);
	DefenderTable = CreateTable(ETeamSide::Defender);

	ViewModels->OnUnitAdded.Remove(UnitAddedHandle);
	UnitAddedHandle = ViewModels->OnUnitAdded.AddUObject(this, &UTeamPanel::HandleUnitAdded);

	ActingSide.Reset();
	Bindings.Reset();
	Bindings.Bind(Battle, UBattleViewModel::FFieldNotificationClassDescriptor::CurrentUnit, this, &ThisClass::HandleCurrentUnitChanged);
}

UTeamTable* UTeamPanel::CreateTable(const ETeamSide Side)
{
	UTeamTable* Table = CreateWidget<UTeamTable>(this, TeamTableClass);
	TeamSwitcher->AddChild(Table);
	Table->SetStyle(HudVisual);
	Table->SetTeam(ViewModels->GetTeam(Side));
	Table->OnDetailsRequested.AddUObject(this, &UTeamPanel::HandleDetailsRequested);
	return Table;
}

void UTeamPanel::ShowPlayerTeam()
{
	ShowTeam(Battle->GetPlayerSide());
}

void UTeamPanel::ShowAITeam()
{
	ShowTeam(OpposingSide(Battle->GetPlayerSide()));
}

void UTeamPanel::ShowAttackerTeam()
{
	ShowTeam(ETeamSide::Attacker);
}

void UTeamPanel::ShowDefenderTeam()
{
	ShowTeam(ETeamSide::Defender);
}

void UTeamPanel::ShowTeam(const ETeamSide Side)
{
	TeamSwitcher->SetActiveWidgetIndex(static_cast<int32>(Side));

	const bool bEnemyShown = Side != Battle->GetPlayerSide();
	EnemyToggle->SetIsChecked(bEnemyShown);
	AllyToggle->SetIsChecked(!bEnemyShown);
	BP_OnTeamSwapped(Side);
}

// A click on the already active button must not leave both unchecked, so the state is always re-applied
void UTeamPanel::OnEnemyToggled(bool bChecked)
{
	ShowAITeam();
}

void UTeamPanel::OnAllyToggled(bool bChecked)
{
	ShowPlayerTeam();
}

void UTeamPanel::HandleCurrentUnitChanged()
{
	const UUnitViewModel* CurrentUnit = Battle->GetCurrentUnit();
	if (!CurrentUnit)
	{
		if (!ActingSide.IsSet())
		{
			ShowPlayerTeam();
		}
		return;
	}
	const ETeamSide Side = CurrentUnit->GetSide();
	if (ActingSide.IsSet() && *ActingSide == Side)
	{
		return;
	}
	ActingSide = Side;
	ShowTeam(OpposingSide(Side));
}

void UTeamPanel::HandleUnitAdded(UUnitViewModel* Unit)
{
	(Unit->GetSide() == ETeamSide::Attacker ? AttackerTable : DefenderTable)->AddUnit(Unit);
}

void UTeamPanel::HandleDetailsRequested(UUnitViewModel* Unit)
{
	OnUnitDetailsRequested.Broadcast(Unit);
}
