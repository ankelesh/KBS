#include "UI/Tactical/HUD/Popups/BattleResultPopup.h"
#include "UI/Tactical/ViewModels/BattleViewModel.h"
#include "KbsGameInstance.h"
#include "UI/Common/HUD/TacticalHudTheme.h"
#include "Components/Border.h"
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

void UBattleResultPopup::SetStyle(const UTacticalHudTheme* Theme)
{
	checkf(Theme, TEXT("UBattleResultPopup: HUD theme is null"));
	CardFrame->SetBrush(Theme->PopupCardBrush);
}

void UBattleResultPopup::Setup(const FBattleResultView& Result)
{
	FText ResultText = LOCTEXT("Draw", "Draw");
	if (!Result.bDraw)
	{
		const FText Controller = Result.bPlayerWon ? LOCTEXT("You", "you") : LOCTEXT("AI", "AI");
		ResultText = FText::Format(LOCTEXT("Winner", "{0} wins ({1})"), GetTeamSideDisplayName(Result.WinnerSide), Controller);
	}
	ResultLabel->SetText(ResultText);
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
