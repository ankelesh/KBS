#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameMechanics/Units/Stats/UnitStatusContainer.h"
#include "UnitTeamSlot.generated.h"

class AUnit;
class UTacticalHUD;
struct FUnitCoreStats;
class UImage;
class UTextBlock;
class UHudVisualDefinition;
class UTacTurnSubsystem;
class UTacGridSubsystem;
class UMaterialInstanceDynamic;

// Light, self-refreshable view of a unit's state for team display.
// Frame = act state, overlays = lost health / death, bottom icons = effects, defend, wait,
// top corners = wards dot and flank delay. All colors and icons come from the HUD visual definition.
UCLASS(Blueprintable)
class KBS_API UUnitTeamSlot : public UUserWidget
{
	GENERATED_BODY()

public:
	// Must be called before SetupUnit
	void SetStyle(const UHudVisualDefinition* InHudVisual);

	// Set up widget with unit reference (binds to unit events, refreshes display)
	UFUNCTION(BlueprintCallable, Category = "Unit Team Slot")
	void SetupUnit(AUnit* InUnit);

	// Clean widget state for pooling/reuse (unbinds events, clears data, hides)
	UFUNCTION(BlueprintCallable, Category = "Unit Team Slot")
	void Clear();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Portrait;

	// Tinted by act state
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> Frame;

	// Unit names are FString in the unit definition, so this text is not localizable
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

	UPROPERTY(BlueprintReadOnly, Category = "State")
	TWeakObjectPtr<AUnit> BoundUnit = nullptr;

private:
	UFUNCTION()
	void OnUnitHealthChange(AUnit* Owner, int32 NewHealth);

	UFUNCTION()
	void OnUnitDied(AUnit* Unit);

	UFUNCTION()
	void OnUnitStatusChanged(AUnit* Unit, EUnitStatus Status);

	UFUNCTION()
	void OnUnitStatsModified(AUnit* Unit, FUnitCoreStats& Stats);

	UFUNCTION()
	void OnEffectsChanged();

	UFUNCTION()
	void OnTurnEvent(AUnit* Unit);

	void Unbind();
	void Refresh();
	void RefreshPortrait();
	void RefreshFrame();
	void RefreshHealth();
	void RefreshEffects();
	void RefreshStatusIcons();
	void RefreshWardsAndFlank();
	static void ShowIcon(UImage* Icon, bool bVisible);

	UTacticalHUD* GetTacticalHUD() const;

	UPROPERTY()
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY()
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem = nullptr;

	UPROPERTY()
	TObjectPtr<UTacGridSubsystem> GridSubsystem = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PortraitMaterial;

public:
	// Blueprint hooks for custom visual effects (empty by default, override to add styling)
	UFUNCTION(BlueprintImplementableEvent, Category = "Unit Team Slot|Visuals")
	void BP_OnUnitDamaged();

	UFUNCTION(BlueprintImplementableEvent, Category = "Unit Team Slot|Visuals")
	void BP_OnUnitDied();
};
