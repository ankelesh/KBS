#include "UI/Tactical/HUD/Popups/BattleResultPopup.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "KbsGameInstance.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

void UBattleResultPopup::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	ReturnButton->OnClicked.AddDynamic(this, &UBattleResultPopup::LeaveBattle);
}

void UBattleResultPopup::Setup(const UBattleTeam* WinnerTeam, const UBattleTeam* PlayerTeam)
{
	FString Result = TEXT("Draw");
	if (WinnerTeam)
	{
		const FString Side = WinnerTeam->GetTeamSide() == ETeamSide::Attacker ? TEXT("Attacker") : TEXT("Defender");
		Result = FString::Printf(TEXT("%s wins (%s)"), *Side, WinnerTeam == PlayerTeam ? TEXT("you") : TEXT("AI"));
	}
	ResultLabel->SetText(FText::FromString(Result));
	ExplanationLabel->SetText(FText::FromString(
		TEXT("The battle is over. Leave combat to return to team setup and build another fight.")));
}

void UBattleResultPopup::LeaveBattle()
{
	UKbsGameInstance* GI = GetWorld()->GetGameInstance<UKbsGameInstance>();
	checkf(GI && GI->HasPendingBattle(), TEXT("UBattleResultPopup: no battle to return from"));

	const FName ReturnLevel = GI->GetPendingBattle().ReturnLevelName;
	GI->ClearPendingBattle();
	UGameplayStatics::OpenLevel(this, ReturnLevel);
}
