#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "CombatLogPanel.generated.h"

class UBorder;
class UButton;
class UTextBlock;
class UScrollBox;
class UCombatLogViewModel;
class UHudVisualDefinition;
struct FTacticalHudContext;

// Collapsible, scrollable text feed of the tactical log
UCLASS()
class KBS_API UCombatLogPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	void Init(const FTacticalHudContext& Context);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UBorder> Frame;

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

	void HandleLinesChanged();
	void SetCollapsed(bool bInCollapsed);
	void ScrollToEndNextTick();

	UPROPERTY(Transient)
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UCombatLogViewModel> CombatLog = nullptr;

	FViewModelBindings Bindings;
	bool bCollapsed = false;
};
