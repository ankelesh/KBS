#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BattleResultPopup.generated.h"

class UBattleTeam;
class UTextBlock;
class UButton;

// Shown after a battle started from the team picker: announces the result and leads back.
UCLASS(Blueprintable)
class KBS_API UBattleResultPopup : public UUserWidget
{
	GENERATED_BODY()
public:
	// WinnerTeam is null on a draw
	void Setup(const UBattleTeam* WinnerTeam, const UBattleTeam* PlayerTeam);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> ResultLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> ExplanationLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UButton> ReturnButton;

private:
	UFUNCTION()
	void LeaveBattle();
};
