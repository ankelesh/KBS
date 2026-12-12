#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "UI/Tactical/HUD/HudRequests.h"
#include "UnitTeamSlot.generated.h"

class UUnitViewModel;
struct FUnitEffectSummary;
class UImage;
class UTextBlock;
class UHudVisualDefinition;
class UMaterialInstanceDynamic;

// Team display of one unit, bound to its unit ViewModel.
// Frame = act state, overlays = lost health / death, bottom icons = effects, defend, wait,
// top corners = wards dot and flank delay. All colors and icons come from the HUD visual definition.
UCLASS(Blueprintable)
class KBS_API UUnitTeamSlot : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnUnitDetailsRequested OnDetailsRequested;

	// Must be called before SetViewModel
	void SetStyle(const UHudVisualDefinition* InHudVisual);

	void SetViewModel(UUnitViewModel* InUnit);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Portrait;

	// Tinted by act state
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Frame;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> Name;

	// Grows from the bottom with lost health; dark red over the whole portrait when dead
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> HPOverlay;

	// Reserved for damage-over-time tinting; collapsed until the DoT source field exists
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> DotOverlay;

	// Green / red / yellow by effect polarity mix, collapsed without effects
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> EffectSemaphore;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> DefendingIcon;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> WaitingIcon;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> WardDot;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UTextBlock> FlankDelayText;

private:
	void HandleNameChanged();
	void HandlePortraitChanged();
	void HandleActStateChanged();
	void HandleHealthChanged();
	void HandleEffectsChanged();
	void HandleDefendingChanged();
	void HandleWaitedChanged();
	void HandleWardsChanged();
	void HandleFlankChanged();
	static void ShowIcon(UImage* Icon, bool bVisible);
	static FText EffectsTooltip(const FUnitEffectSummary& Effects);

	UPROPERTY(Transient)
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UUnitViewModel> Unit = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PortraitMaterial;

	FViewModelBindings Bindings;
};
