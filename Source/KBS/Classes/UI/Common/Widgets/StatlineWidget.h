#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "StatlineTypes.h"
#include "StatlineWidget.generated.h"

class UTextBlock;
class UWidget;
class UHorizontalBox;
class UImage;

// Initiative, accuracy, damage resistance (hidden at 0) and status icons. Dumb view.
// Chip captions ("Ini", "Acc") are static text in the Blueprint.
UCLASS(Blueprintable)
class KBS_API UStatlineWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Statline")
	void SetStyle(const FStatlineStyle& NewStyle);

	UFUNCTION(BlueprintCallable, Category = "Statline")
	void ApplySetup(const FStatlineSetup& Setup);

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> InitiativeText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> AccuracyText;

	// Whole chip, collapsed when resistance is 0
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidget> DamageResistanceChip;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> DamageResistanceText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UHorizontalBox> StatusContainer;

private:
	UPROPERTY(Transient)
	FStatlineStyle Style;

	// Reused across refreshes; extras are collapsed
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> StatusImages;
};
