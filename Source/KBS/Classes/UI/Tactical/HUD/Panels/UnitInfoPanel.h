#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FieldNotificationId.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "UI/Common/Widgets/WidgetSlotPool.h"
#include "UI/Tactical/HUD/HudRequests.h"
#include "UnitInfoPanel.generated.h"

class UHudVisualDefinition;
class UTacticalHudTheme;
class UBattleViewModel;
class UUnitViewModel;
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
struct FTacticalHudContext;

// Shared body of the current/hovered unit panels: medallion, name, passives, effect list, armour, weapons, statline.
// Shows the unit ViewModel a Battle VM field points at; subclasses only pick the field and its getter.
UCLASS(Abstract, Blueprintable)
class KBS_API UUnitInfoPanel : public UUserWidget
{
	GENERATED_BODY()

public:
	FOnUnitDetailsRequested OnUnitDetailsRequested;

	void Init(const FTacticalHudContext& Context);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	// Mirrors the medallion horizontally (sockets, portrait); the info column and all text stay as they are
	virtual bool IsMirrored() const { return false; }

	// Battle VM field that notifies when GetShownUnit changes
	virtual UE::FieldNotification::FFieldId GetShownUnitField() const
		PURE_VIRTUAL(UUnitInfoPanel::GetShownUnitField, return UE::FieldNotification::FFieldId(););
	virtual UUnitViewModel* GetShownUnit(const UBattleViewModel& InBattle) const
		PURE_VIRTUAL(UUnitInfoPanel::GetShownUnit, return nullptr;);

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

private:
	UFUNCTION()
	void OnDetailsClicked();

	void HandleShownUnitChanged();
	void RefreshName();
	// Medallion fields change together; they mark it dirty and NativeTick redraws once
	void MarkMedallionDirty();
	// Medallion plus the effect list: the first buff and debuff go into the medallion
	void RefreshMedallion();
	void RefreshPassives();
	void RefreshArmour();
	void RefreshWeapons();
	void RefreshStatline();

	UPROPERTY(Transient)
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<const UTacticalHudTheme> Theme = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UBattleViewModel> Battle = nullptr;

	// Null hides the panel
	UPROPERTY(Transient)
	TObjectPtr<UUnitViewModel> ShownUnit = nullptr;

	UPROPERTY(Transient)
	FWidgetSlotPool PassiveSlots;

	UPROPERTY(Transient)
	FWidgetSlotPool EffectSlots;

	UPROPERTY(Transient)
	FWidgetSlotPool WeaponBadges;

	bool bMedallionDirty = false;

	FViewModelBindings BattleBindings;
	FViewModelBindings UnitBindings;
};
