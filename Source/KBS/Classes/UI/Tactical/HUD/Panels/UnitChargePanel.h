#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "UI/Common/Widgets/WidgetSlotPool.h"
#include "UI/Common/Widgets/HudTextStyle.h"
#include "UnitChargePanel.generated.h"

class UBattleViewModel;
class UUnitChargeSlot;
class UUnitViewModel;
class UBorder;
class UTextBlock;
class UHorizontalBox;
struct FTacticalHudContext;

// Charge counters of the current unit; collapsed while the unit has none.
UCLASS(Blueprintable)
class KBS_API UUnitChargePanel : public UUserWidget
{
	GENERATED_BODY()

public:
	void Init(const FTacticalHudContext& Context);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UBorder> ChargeCard;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> ChargesHeader;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UHorizontalBox> ChargeSlotContainer;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UUnitChargeSlot> ChargeSlotClass;

	// Optional: pin display order and/or filter to a subset of tags.
	// If empty, all tracked tags are shown sorted alphabetically by tag name.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Charges")
	TArray<FGameplayTag> TagsToDisplay;

private:
	void HandleCurrentUnitChanged();
	void HandleChargesChanged();

	FHudTextStyle TextStyle;

	UPROPERTY(Transient)
	TObjectPtr<UBattleViewModel> Battle = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UUnitViewModel> ShownUnit = nullptr;

	UPROPERTY(Transient)
	FWidgetSlotPool ChargeSlots;

	FViewModelBindings BattleBindings;
	FViewModelBindings UnitBindings;
};
