#include "UI/Tactical/HUD/Popups/BattleResultPopup.h"
#include "GameMechanics/Tactical/Grid/BattleTeam.h"
#include "KbsGameInstance.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

#define LOCTEXT_NAMESPACE "BattleResultPopup"

void UBattleResultPopup::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	ReturnButton->OnClicked.AddDynamic(this, &UBattleResultPopup::LeaveBattle);
}

void UBattleResultPopup::Setup(const UBattleTeam* WinnerTeam, const UBattleTeam* PlayerTeam)
{
	FText Result = LOCTEXT("Draw", "Draw");
	if (WinnerTeam)
	{
		const FText Controller = WinnerTeam == PlayerTeam ? LOCTEXT("You", "you") : LOCTEXT("AI", "AI");
		Result = FText::Format(LOCTEXT("Winner", "{0} wins ({1})"),
			GetTeamSideDisplayName(WinnerTeam->GetTeamSide()), Controller);
	}
	ResultLabel->SetText(Result);
	ExplanationLabel->SetText(LOCTEXT("Explanation",
		"The battle is over. Leave combat to return to team setup and build another fight."));
}

void UBattleResultPopup::LeaveBattle()
{
	UKbsGameInstance* GI = GetWorld()->GetGameInstance<UKbsGameInstance>();
	checkf(GI && GI->HasPendingBattle(), TEXT("UBattleResultPopup: no battle to return from"));

	const FName ReturnLevel = GI->GetPendingBattle().ReturnLevelName;
	GI->ClearPendingBattle();
	UGameplayStatics::OpenLevel(this, ReturnLevel);
}

#undef LOCTEXT_NAMESPACE
