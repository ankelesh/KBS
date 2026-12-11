#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "AbilityTipPanel.generated.h"

class UAbilityViewModel;
class UBorder;
struct FSlateBrush;
struct FHudTextStyle;
class UButton;
class UTextBlock;
class UWidget;

// Tooltip card for the selected ability. Maximized: name + description + targeting; minimized: name only.
// Minimized state is a user preference and survives ability/unit changes.
UCLASS(Blueprintable)
class KBS_API UAbilityTipPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetStyle(const FSlateBrush& CardBrush, const FHudTextStyle& TextStyle);

	void ShowAbility(const UAbilityViewModel* Ability);

	UFUNCTION(BlueprintCallable, Category = "Ability Tip")
	void Clear();

	UFUNCTION(BlueprintCallable, Category = "Ability Tip")
	void SetMinimized(bool bInMinimized);

	UFUNCTION(BlueprintPure, Category = "Ability Tip")
	bool IsMinimized() const { return bMinimized; }

	// Swap the minimize button glyph or animate the body
	UFUNCTION(BlueprintImplementableEvent, Category = "Ability Tip|Events")
	void BP_OnMinimizedChanged(bool bNewMinimized);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UBorder> TipRoot;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> AbilityNameText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> MinimizeButton;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> MinimizeGlyph;

	// Collapsed while minimized; hosts the description and targeting texts
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidget> BodyContainer;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> DescriptionText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> TargetingText;

private:
	UFUNCTION()
	void OnMinimizeClicked();

	void ApplyMinimized();

	bool bMinimized = false;
};
