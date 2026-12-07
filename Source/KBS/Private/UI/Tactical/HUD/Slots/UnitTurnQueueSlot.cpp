#include "UI/Tactical/HUD/Slots/UnitTurnQueueSlot.h"
#include "UI/Common/HUD/HudVisualDefinition.h"
#include "UI/Common/HUD/UnitActState.h"
#include "UI/Common/HUD/UnitPortrait.h"
#include "GameMechanics/Units/Unit.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacGridSubsystem.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void UUnitTurnQueueSlot::SetStyle(const UHudVisualDefinition* InHudVisual)
{
	checkf(InHudVisual, TEXT("UUnitTurnQueueSlot: HUD visual definition is null"));
	HudVisual = InHudVisual;

	const FStatusIndicatorStyle& Status = HudVisual->StatusIndicators;
	checkf(Status.WaitingIcon, TEXT("UUnitTurnQueueSlot: waiting icon is not set in the HUD visual definition"));

	TurnSubsystem = GetWorld()->GetSubsystem<UTacTurnSubsystem>();
	GridSubsystem = GetWorld()->GetSubsystem<UTacGridSubsystem>();
	checkf(TurnSubsystem && GridSubsystem, TEXT("UUnitTurnQueueSlot: tactical subsystems not found"));

	PortraitMaterial = UnitPortrait::Bind(Portrait, HudVisual, this);
	WaitingIcon->SetBrushFromTexture(Status.WaitingIcon);
	WaitingIcon->SetColorAndOpacity(Status.IconColor);
	InitiativeLabel->SetColorAndOpacity(FSlateColor(Status.FlankDelayColor));
}

void UUnitTurnQueueSlot::SetupSlot(AUnit* Unit, const int32 RolledInitiative, const bool bIsCurrentUnit)
{
	check(Unit);
	checkf(HudVisual, TEXT("UUnitTurnQueueSlot: SetStyle must precede SetupSlot"));
	TrackedUnit = Unit;

	// Enemy portraits are mirrored to look towards the player's side
	const bool bAlly = Unit->GetTeamSide() == GridSubsystem->GetPlayerTeam()->GetTeamSide();
	UnitPortrait::Apply(Portrait, PortraitMaterial, UnitPortrait::FromUnit(Unit, !bAlly));

	// A negative initiative marks a waiting unit: the wait icon takes the place of the number
	const bool bWaiting = RolledInitiative < 0;
	InitiativeLabel->SetText(FText::AsNumber(RolledInitiative));
	InitiativeLabel->SetVisibility(bWaiting ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	WaitingIcon->SetVisibility(bWaiting ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

	const FTurnQueueStyle& Queue = HudVisual->TurnQueue;
	Frame->SetColorAndOpacity(bIsCurrentUnit ? Queue.CurrentUnitFrameColor : (bAlly ? Queue.AllyFrameColor : Queue.EnemyFrameColor));

	const FMedallionStyle& Medallion = HudVisual->Medallion;
	FLinearColor ActColor;
	switch (UnitActState::Resolve(Unit, TurnSubsystem->GetTurnState(Unit)))
	{
	case EMedallionActState::CannotAct: ActColor = Medallion.CannotActColor; break;
	case EMedallionActState::Acted:     ActColor = Medallion.ActedColor; break;
	case EMedallionActState::CanAct:    ActColor = Medallion.CanActColor; break;
	default: checkNoEntry(); return;
	}
	ActSemaphore->SetColorAndOpacity(ActColor);

	SetVisibility(ESlateVisibility::Visible);
}

void UUnitTurnQueueSlot::Clear()
{
	TrackedUnit = nullptr;
	SetVisibility(ESlateVisibility::Collapsed);
}

FReply UUnitTurnQueueSlot::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.IsMouseButtonDown(EKeys::RightMouseButton))
	{
		if (AUnit* Unit = TrackedUnit.Get())
		{
			OnDetailsRequested.Broadcast(Unit);
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}
