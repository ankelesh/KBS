#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CombatLogPanel.generated.h"

class UButton;
class UTextBlock;
class UScrollBox;
class UTacLogSubsystem;
class UHudVisualDefinition;

// Collapsible, scrollable text feed of the tactical log
UCLASS()
class KBS_API UCombatLogPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	// Must be called once before the panel is shown
	void SetStyle(const UHudVisualDefinition* InHudVisual);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> ToggleButton;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> ToggleCaption;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UScrollBox> LogScroll;

	// Word wrap must be enabled on this block in the designer
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> LogText;

private:
	UFUNCTION()
	void HandleToggleClicked();

	UFUNCTION()
	void HandleEventClosed(const FString& EventText);

	void SetCollapsed(bool bInCollapsed);
	void ScrollToEndNextTick();

	UPROPERTY()
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY()
	TObjectPtr<UTacLogSubsystem> LogSubsystem = nullptr;

	FString Accumulated;
	bool bCollapsed = false;
};
