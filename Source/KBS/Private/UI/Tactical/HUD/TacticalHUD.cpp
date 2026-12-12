#include "UI/Tactical/HUD/TacticalHUD.h"
#include "UI/Tactical/HUD/Popups/UnitDetailsPopup.h"
#include "UI/Tactical/HUD/Popups/UnitSpellbookPopup.h"
#include "UI/Tactical/HUD/Popups/BattleResultPopup.h"
#include "KbsGameInstance.h"
#include "UI/Tactical/HUD/Panels/UnitChargePanel.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "UI/Tactical/HUD/Panels/TurnQueuePanel.h"
#include "UI/Tactical/HUD/Panels/AbilityPanel.h"
#include "UI/Tactical/HUD/Panels/CombatLogPanel.h"
#include "UI/Tactical/HUD/Panels/ActionHistoryPanel.h"
#include "UI/Tactical/HUD/Panels/CurrentUnitPanel.h"
#include "UI/Tactical/HUD/Panels/HoveredUnitPanel.h"
#include "UI/Tactical/HUD/Panels/TeamPanel.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "Components/Widget.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/TacticalHudTheme.h"

namespace
{
	// Above the HUD itself.
	constexpr int32 BattleResultZOrder = 10;
}

const UTacticalHudTheme* UTacticalHUD::GetHudTheme() const
{
	const UTacticalHudTheme* Theme = GetHudVisual()->Theme;
	checkf(Theme, TEXT("Theme is not set in the HUD visual definition"));
	return Theme;
}

void UTacticalHUD::NativeConstruct()
{
	Super::NativeConstruct();

	TurnSubsystem = GetWorld()->GetSubsystem<UTacTurnSubsystem>();
	checkf(TurnSubsystem, TEXT("UTacticalHUD::NativeConstruct - TacTurnSubsystem not found"));

	// Child panels are constructed before the HUD, so they receive the context here
	ViewModels = GetWorld()->GetSubsystem<UTacHudViewModelSubsystem>();
	checkf(ViewModels->IsReady(), TEXT("UTacticalHUD: built before the HUD ViewModels are ready"));
	const FTacticalHudContext Context{GetHudVisual(), GetHudTheme(), ViewModels};
	TurnQueuePanel->Init(Context);
	TeamPanel->Init(Context);
	CurrentUnitPanel->Init(Context);
	HoveredUnitPanel->Init(Context);
	AbilityPanel->Init(Context);
	TurnQueuePanel->OnUnitDetailsRequested.AddUObject(this, &UTacticalHUD::ShowUnitDetailsPopup);
	TeamPanel->OnUnitDetailsRequested.AddUObject(this, &UTacticalHUD::ShowUnitDetailsPopup);
	CurrentUnitPanel->OnUnitDetailsRequested.AddUObject(this, &UTacticalHUD::ShowUnitDetailsPopup);
	HoveredUnitPanel->OnUnitDetailsRequested.AddUObject(this, &UTacticalHUD::ShowUnitDetailsPopup);

	AbilityPanel->OnAbilityRequested.AddUObject(this, &UTacticalHUD::HandleAbilityRequested);
	AbilityPanel->OnSpellbookRequested.AddUObject(this, &UTacticalHUD::ShowSpellbookPopup);
	CombatLogPanel->Init(Context);
	ActionHistoryPanel->Init(Context);
	ChargePanel->Init(Context);

	UnitDetailsPopup->SetStyle(GetHudTheme(), GetHudVisual());
	UnitDetailsPopup->OnCloseRequired.AddDynamic(this, &UTacticalHUD::OnUnitDetailsPopupCloseRequested);
	UnitDetailsPopup->SetVisibility(ESlateVisibility::Collapsed);

	SpellbookPopup->SetStyle(GetHudTheme());
	SpellbookPopup->OnCloseRequired.AddDynamic(this, &UTacticalHUD::OnSpellbookPopupCloseRequested);
	SpellbookPopup->OnAbilityRequested.AddUObject(this, &UTacticalHUD::HandleAbilityRequested);
	SpellbookPopup->SetVisibility(ESlateVisibility::Collapsed);

	ModalBlocker->SetVisibility(ESlateVisibility::Collapsed);
	ActivePopup = nullptr;

	BattleBindings.Bind(ViewModels->GetBattle(), UBattleViewModel::FFieldNotificationClassDescriptor::Result, this, &ThisClass::HandleBattleResultChanged);
}

void UTacticalHUD::NativeDestruct()
{
	BattleBindings.Reset();
	TurnQueuePanel->OnUnitDetailsRequested.RemoveAll(this);
	TeamPanel->OnUnitDetailsRequested.RemoveAll(this);
	CurrentUnitPanel->OnUnitDetailsRequested.RemoveAll(this);
	HoveredUnitPanel->OnUnitDetailsRequested.RemoveAll(this);
	AbilityPanel->OnAbilityRequested.RemoveAll(this);
	AbilityPanel->OnSpellbookRequested.RemoveAll(this);
	UnitDetailsPopup->OnCloseRequired.RemoveDynamic(this, &UTacticalHUD::OnUnitDetailsPopupCloseRequested);
	SpellbookPopup->OnCloseRequired.RemoveDynamic(this, &UTacticalHUD::OnSpellbookPopupCloseRequested);
	SpellbookPopup->OnAbilityRequested.RemoveAll(this);
	if (BattleResultPopup)
	{
		BattleResultPopup->RemoveFromParent();
		BattleResultPopup = nullptr;
	}
	Super::NativeDestruct();
}

FReply UTacticalHUD::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// The popup handles its own clicks, so a click reaching the HUD while it is open landed on the blocker
	if (UnitDetailsPopup->IsVisible())
	{
		HideUnitDetailsPopup();
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UTacticalHUD::HandleBattleResultChanged()
{
	const FBattleResultView& Result = ViewModels->GetBattle()->GetResult();
	// Only picker-started battles have somewhere to return to
	if (!Result.bOver || !GetGameInstance<UKbsGameInstance>()->HasPendingBattle())
	{
		return;
	}

	// An open popup would hand input back to the game when closed.
	HideUnitDetailsPopup();
	HideSpellbookPopup();

	checkf(BattleResultPopupClass, TEXT("BattleResultPopupClass is not set in HUD Blueprint"));
	checkf(!BattleResultPopup, TEXT("UTacticalHUD: battle result shown twice"));
	BattleResultPopup = CreateWidget<UBattleResultPopup>(GetOwningPlayer(), BattleResultPopupClass);
	BattleResultPopup->AddToViewport(BattleResultZOrder);
	BattleResultPopup->SetStyle(GetHudTheme());
	BattleResultPopup->Setup(Result);
	ShowPopup(BattleResultPopup);
}

void UTacticalHUD::ShowUnitDetailsPopup(UUnitViewModel* Unit)
{
	checkf(Unit, TEXT("UTacticalHUD::ShowUnitDetailsPopup - Unit is null"));
	UnitDetailsPopup->SetupFromUnit(Unit);
	ShowPopup(UnitDetailsPopup);
}

void UTacticalHUD::HideUnitDetailsPopup()
{
	UnitDetailsPopup->Clear();
	HidePopup(UnitDetailsPopup);
}

void UTacticalHUD::OnUnitDetailsPopupCloseRequested()
{
	HideUnitDetailsPopup();
}

void UTacticalHUD::ShowSpellbookPopup(UUnitViewModel* Unit)
{
	checkf(Unit, TEXT("UTacticalHUD::ShowSpellbookPopup - Unit is null"));
	SpellbookPopup->SetupFromUnit(Unit);
	ShowPopup(SpellbookPopup);
}

void UTacticalHUD::HideSpellbookPopup()
{
	SpellbookPopup->Clear();
	HidePopup(SpellbookPopup);
}

void UTacticalHUD::OnSpellbookPopupCloseRequested()
{
	HideSpellbookPopup();
}

void UTacticalHUD::HandleAbilityRequested(UAbilityViewModel* Ability)
{
	TurnSubsystem->AbilityClicked(ViewModels->ResolveAbility(Ability));
}

void UTacticalHUD::ShowPopup(UUserWidget* PopupWidget)
{
	checkf(!ActivePopup, TEXT("UTacticalHUD: %s opened while %s is open"), *PopupWidget->GetName(), *ActivePopup->GetName());
	ActivePopup = PopupWidget;
	ModalBlocker->SetVisibility(ESlateVisibility::Visible);
	PopupWidget->SetVisibility(ESlateVisibility::Visible);
	PopupWidget->SetKeyboardFocus();

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(PopupWidget->TakeWidget());
	APlayerController* PC = GetOwningPlayer();
	PC->SetInputMode(InputMode);
	PC->bShowMouseCursor = true;
}

void UTacticalHUD::HidePopup(UUserWidget* PopupWidget)
{
	PopupWidget->SetVisibility(ESlateVisibility::Collapsed);
	if (PopupWidget != ActivePopup)
	{
		return;
	}
	ActivePopup = nullptr;
	ModalBlocker->SetVisibility(ESlateVisibility::Collapsed);

	APlayerController* PC = GetOwningPlayer();
	PC->SetInputMode(FInputModeGameAndUI());
	PC->bShowMouseCursor = true;
}
