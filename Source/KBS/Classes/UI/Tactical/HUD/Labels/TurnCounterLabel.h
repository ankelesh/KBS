#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "TurnCounterLabel.generated.h"

class UBattleViewModel;
class UHudVisualDefinition;
class UTacticalHudTheme;
class UButton;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTurnCounterToggleClicked);

UCLASS()
class KBS_API UTurnCounterLabel : public UUserWidget
{
	GENERATED_BODY()

public:
	// Fired when the player presses the label; the owner decides what it collapses
	UPROPERTY(BlueprintAssignable, Category = "Events")
	FOnTurnCounterToggleClicked OnToggleClicked;

	// Must be called before SetCollapsed
	void SetStyle(const UTacticalHudTheme* Theme, const UHudVisualDefinition* InHudVisual);

	// Switches the glyph under the turn number
	void SetCollapsed(bool bCollapsed);

	void SetViewModel(UBattleViewModel* InBattle);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// UI Components
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UBorder* TurnBorder;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* TurnNumber;
	
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* Explanation;

	// The whole label is the collapse button
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UButton> ToggleButton;

	// Collapse / expand glyph below the number
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> ToggleGlyph;

	UPROPERTY(Transient)
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBattleViewModel> Battle = nullptr;

private:
	void HandleRoundChanged();

	FViewModelBindings Bindings;

	UFUNCTION()
	void HandleToggleClicked();
	
public:
	// Blueprint hook for custom visual styling when turn updates
	UFUNCTION(BlueprintImplementableEvent, Category = "Turn Counter|Visuals")
	void BP_OnTurnUpdated(int32 Turn);
};
