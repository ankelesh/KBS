#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TeamGridPanel.generated.h"

class UUnitDefinition;
class UTeamUnitSlot;
class UGridPanel;
struct FTeamFormation;

UCLASS(Blueprintable)
class KBS_API UTeamGridPanel : public UUserWidget
{
	GENERATED_BODY()
public:
	void RefreshFromFormation(const FTeamFormation& Formation);

	// Called by TeamUnitSlot on drop/clear, routed to PickerHUD
	void NotifyDrop(UUnitDefinition* Definition, int32 Lane, int32 Rank);
	void NotifyClear(int32 Lane, int32 Rank);

	DECLARE_DELEGATE_ThreeParams(FOnUnitDropped, UUnitDefinition*, int32, int32);
	FOnUnitDropped OnUnitDropped;

	DECLARE_DELEGATE_TwoParams(FOnSlotCleared, int32, int32);
	FOnSlotCleared OnSlotCleared;

protected:
	virtual void NativeOnInitialized() override;

	// Filled at runtime: one column per lane, one row per rank (front rank on top)
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UGridPanel> SlotGrid;
	UPROPERTY(EditDefaultsOnly, Category = "Picker") TSubclassOf<UTeamUnitSlot> SlotClass;

private:
	UPROPERTY() TArray<TObjectPtr<UTeamUnitSlot>> CreatedSlots; // [Rank*Lanes+Lane]
};
