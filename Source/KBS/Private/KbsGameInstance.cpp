#include "KbsGameInstance.h"
#include "Kismet/GameplayStatics.h"

void UKbsGameInstance::SetPendingBattle(const FTacticalBattleSetup& Setup)
{
	PendingBattle = Setup;
}

void UKbsGameInstance::ClearPendingBattle()
{
	PendingBattle = FTacticalBattleSetup{};
}

void UKbsGameInstance::ReturnFromBattle()
{
	checkf(HasPendingBattle(), TEXT("UKbsGameInstance: no battle to return from"));
	const FName ReturnLevel = PendingBattle.ReturnLevelName;
	ClearPendingBattle();
	UGameplayStatics::OpenLevel(this, ReturnLevel);
}
