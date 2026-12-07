#include "UI/Tactical/HUD/Panels/TurnQueuePanel.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "GameMechanics/Units/Unit.h"
#include "UI/Tactical/HUD/Slots/UnitTurnQueueSlot.h"
#include "UI/Tactical/HUD/TacticalHUD.h"
#include "Components/VerticalBox.h"
#include "Components/TextBlock.h"
#include "UI/Tactical/HUD/Labels/TurnCounterLabel.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/HUD/TacticalHudContext.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Tactical/Controller/TacticalGameController.h"

void UTurnQueuePanel::NativeConstruct()
{
	Super::NativeConstruct();

	// Get turn subsystem
	if (UWorld* World = GetWorld())
	{
		TurnSubsystem = World->GetSubsystem<UTacTurnSubsystem>();
		checkf(TurnSubsystem, TEXT("UTurnQueuePanel::NativeConstruct - TurnSubsystem not found"));
	}

	// Get owning HUD
	ATacticalGameController* TacticalController = Cast<ATacticalGameController>(GetOwningPlayer());
	checkf(TacticalController, TEXT("USpellbookSlot::OnSpellbookButtonClicked - TacticalGameController is null"));

	OwningHUD = TacticalController->GetTacticalHUD();
	checkf(OwningHUD, TEXT("USpellbookSlot::OnSpellbookButtonClicked - TacticalHUD is null"));

	checkf(UnitTurnQueueSlotClass, TEXT("UnitTurnQueueSlotClass not set in TurnQueuePanel"));
	HudVisual = OwningHUD->GetHudVisual();

	TurnCounter->SetStyle(HudVisual);
	TurnCounter->OnToggleClicked.AddDynamic(this, &UTurnQueuePanel::OnToggleClicked);
	SetCollapsed(HudVisual->TurnQueue.bCollapsedByDefault);

	// Pre-allocate current unit slot
	CurrentUnitSlot = CreateWidget<UUnitTurnQueueSlot>(this, UnitTurnQueueSlotClass);
	CurrentUnitSlot->SetStyle(HudVisual);
	CurrentUnitContainer->AddChild(CurrentUnitSlot);
	CurrentUnitSlot->OnDetailsRequested.AddDynamic(this, &UTurnQueuePanel::OnUnitDetailsRequested);
	CurrentUnitSlot->SetVisibility(ESlateVisibility::Collapsed);

	// Pre-allocate all 10 queue slots
	QueueSlots.Reserve(MAX_QUEUE_SLOTS);
	for (int32 i = 0; i < MAX_QUEUE_SLOTS; ++i)
	{
		UUnitTurnQueueSlot* UtqSlot = CreateWidget<UUnitTurnQueueSlot>(this, UnitTurnQueueSlotClass);
		UtqSlot->SetStyle(HudVisual);
		QueueContainer->AddChild(UtqSlot);
		UtqSlot->OnDetailsRequested.AddDynamic(this, &UTurnQueuePanel::OnUnitDetailsRequested);
		UtqSlot->SetVisibility(ESlateVisibility::Collapsed);
		QueueSlots.Add(UtqSlot);
	}

	// Bind to turn start event and sync initial state after slots are ready
	TurnSubsystem->OnTurnStart.AddDynamic(this, &UTurnQueuePanel::OnTurnStart);
	if (TurnSubsystem->GetCurrentUnit())
	{
		UpdatePanel();
	}
}

void UTurnQueuePanel::NativeDestruct()
{
	TurnSubsystem->OnTurnStart.RemoveDynamic(this, &UTurnQueuePanel::OnTurnStart);
	TurnCounter->OnToggleClicked.RemoveDynamic(this, &UTurnQueuePanel::OnToggleClicked);

	CurrentUnitSlot->OnDetailsRequested.RemoveDynamic(this, &UTurnQueuePanel::OnUnitDetailsRequested);

	for (UUnitTurnQueueSlot* UtqSlot : QueueSlots)
	{
		UtqSlot->OnDetailsRequested.RemoveDynamic(this, &UTurnQueuePanel::OnUnitDetailsRequested);
	}

	Clear();

	Super::NativeDestruct();
}

void UTurnQueuePanel::Init(const FTacticalHudContext& Context)
{
	TurnCounter->SetViewModel(Context.ViewModels->GetBattle());
}

void UTurnQueuePanel::OnTurnStart(AUnit* Unit)
{
	UpdatePanel();
}

void UTurnQueuePanel::OnUnitDetailsRequested(AUnit* Unit)
{
	OwningHUD->ShowUnitDetailsPopup(Unit);
}

void UTurnQueuePanel::OnToggleClicked()
{
	SetCollapsed(!bCollapsed);
}

void UTurnQueuePanel::SetCollapsed(const bool bInCollapsed)
{
	bCollapsed = bInCollapsed;
	Content->SetVisibility(bCollapsed ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	TurnCounter->SetCollapsed(bCollapsed);
}

void UTurnQueuePanel::UpdatePanel()
{
	AUnit* CurrentUnit = TurnSubsystem->GetCurrentUnit();
	UpdateCurrentUnitSlot(CurrentUnit);

	const TArray<AUnit*> RemainingUnits = TurnSubsystem->GetRemainingUnits();
	UpdateQueueSlots(RemainingUnits);

	const int32 Hidden = RemainingUnits.Num() - MAX_QUEUE_SLOTS;
	OverflowText->SetText(FText::FromString(FString::Printf(TEXT("+%d"), Hidden)));
	OverflowText->SetVisibility(Hidden > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UTurnQueuePanel::UpdateCurrentUnitSlot(AUnit* CurrentUnit)
{
	if (CurrentUnit)
	{
		int32 Initiative = TurnSubsystem->GetUnitInitiative(CurrentUnit);
		CurrentUnitSlot->SetupSlot(CurrentUnit, Initiative, true);
	}
	else
	{
		CurrentUnitSlot->Clear();
	}
}

void UTurnQueuePanel::UpdateQueueSlots(const TArray<AUnit*>& RemainingUnits)
{
	for (int32 i = 0; i < MAX_QUEUE_SLOTS; ++i)
	{
		if (i < RemainingUnits.Num() && RemainingUnits[i])
		{
			AUnit* Unit = RemainingUnits[i];
			int32 Initiative = TurnSubsystem->GetUnitInitiative(Unit);
			QueueSlots[i]->SetupSlot(Unit, Initiative, false);
		}
		else
		{
			QueueSlots[i]->Clear();
		}
	}
}

void UTurnQueuePanel::Clear()
{
	CurrentUnitSlot->Clear();

	for (UUnitTurnQueueSlot* UtqSlot : QueueSlots)
	{
		UtqSlot->Clear();
	}
}
