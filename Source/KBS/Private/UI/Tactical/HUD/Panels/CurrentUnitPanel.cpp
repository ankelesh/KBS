#include "UI/Tactical/HUD/Panels/CurrentUnitPanel.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"

void UCurrentUnitPanel::NativeConstruct()
{
	Super::NativeConstruct();
	bBindPassiveEvents = true;
	SetUnit(TurnSubsystem->GetCurrentUnit());
}

void UCurrentUnitPanel::HandleTurnStarted(AUnit* Unit)
{
	SetUnit(Unit);
}
