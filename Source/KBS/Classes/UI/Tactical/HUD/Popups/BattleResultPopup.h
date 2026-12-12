#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "BattleResultPopup.generated.h"

class UBorder;
class UTacticalHudTheme;
class UTextBlock;
class UButton;
struct FBattleResultView;

// Shown after a battle started from the team picker: announces the result and leads back.
UCLASS(Blueprintable)
class KBS_API UBattleResultPopup : public UUserWidget
{
	GENERATED_BODY()
public:
	void SetStyle(const UTacticalHudTheme* Theme);
	void Setup(const FBattleResultView& Result);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UBorder> CardFrame;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> ResultLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> ExplanationLabel;
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UButton> ReturnButton;

private:
	UFUNCTION()
	void LeaveBattle();
};
