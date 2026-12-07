#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameMechanics/Units/Stats/UnitStatusContainer.h"
#include "UI/Common/Widgets/WeaponBadgeTypes.h"
#include "UI/Common/Widgets/ArmourTypes.h"
#include "UnitInfoPanel.generated.h"

class AUnit;
class UTacticalHUD;
class UTacTurnSubsystem;
class UTacGridSubsystem;
class UHudVisualDefinition;
class UMedallionWidget;
class UArmourRowWidget;
class UStatlineWidget;
class UWeaponBadgeWidget;
class UBattleEffectSlotSnapshot;
class UPassiveAbilitySlot;
class UBorder;
class UTextBlock;
class UHorizontalBox;
class UButton;
struct FUnitCoreStats;
struct FMedallionSetup;

// Shared body of the current/hovered unit panels: medallion, name, passives, effect list, armour, weapons, statline.
// Converts the unit into brick setups and refreshes on every change the unit or the turn order reports.
// Subclasses only decide which unit is shown.
UCLASS(Abstract, Blueprintable)
class KBS_API UUnitInfoPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	// Unbind from the unit and hide
	UFUNCTION(BlueprintCallable, Category = "Unit Info Panel")
	void Clear();

	UFUNCTION(BlueprintImplementableEvent, Category = "Unit Info Panel|Events")
	void BP_OnUnitChanged(AUnit* NewUnit);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// Shows the unit (null clears), binds to its change events
	void SetUnit(AUnit* Unit);
	AUnit* GetUnit() const { return ShownUnit; }

	// Default: refresh the shown unit, its act state depends on the turn order
	virtual void HandleTurnStarted(AUnit* Unit);

	UPROPERTY(Transient)
	TObjectPtr<UTacTurnSubsystem> TurnSubsystem = nullptr;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> DetailsButton;

	// Card behind the info rows; coloured from the HUD visual definition
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UBorder> InfoCard;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UMedallionWidget> Medallion;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> UnitNameText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UHorizontalBox> PassiveContainer;

	// Effects that did not fit into the medallion; collapsed when empty
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UHorizontalBox> EffectContainer;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UArmourRowWidget> ArmourRow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UHorizontalBox> WeaponContainer;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UStatlineWidget> Statline;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UPassiveAbilitySlot> PassiveAbilitySlotClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UBattleEffectSlotSnapshot> BattleEffectSlotSnapshotClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UWeaponBadgeWidget> WeaponBadgeClass;

	// Passive slots flash on trigger only where the unit is live (current unit panel)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Unit Info Panel")
	bool bBindPassiveEvents = false;

private:
	UFUNCTION()
	void OnDetailsClicked();
	UFUNCTION()
	void OnUnitHealthChanged(AUnit* Unit, int32 NewHealth);
	UFUNCTION()
	void OnUnitStatusChanged(AUnit* Unit, EUnitStatus Status);
	UFUNCTION()
	void OnUnitStatsModified(AUnit* Unit, FUnitCoreStats& Stats);
	UFUNCTION()
	void OnEffectsChanged();
	UFUNCTION()
	void OnTurnStartedInternal(AUnit* Unit);
	UFUNCTION()
	void OnTurnEndedInternal(AUnit* Unit);

	void Unbind();
	void Refresh();
	void RefreshEffects(FMedallionSetup& MedallionSetup);
	void RefreshPassives();
	void RefreshWeapons();

	template <typename TWidget>
	static TWidget* EnsureSlot(UUserWidget* Owner, TSubclassOf<TWidget> WidgetClass, UHorizontalBox* Container,
		TArray<TObjectPtr<TWidget>>& Pool, int32 Index);

	UPROPERTY(Transient)
	TObjectPtr<AUnit> ShownUnit = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTacticalHUD> OwningHUD = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UTacGridSubsystem> GridSubsystem = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPassiveAbilitySlot>> PassiveSlots;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UBattleEffectSlotSnapshot>> EffectSlots;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UWeaponBadgeWidget>> WeaponBadges;
};
