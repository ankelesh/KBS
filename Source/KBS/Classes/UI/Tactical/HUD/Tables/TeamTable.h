#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTypes/GridCoordinates.h"
#include "UI/Tactical/HUD/HudRequests.h"
#include "TeamTable.generated.h"

class UUnitTeamSlot;
class UUnitViewModel;
class UUniformGridPanel;
class USizeBox;
class UHudVisualDefinition;

// Fixed grid of unit slots matching the deployable area. Units beyond it (summons) go to a separate grid below,
// which shows one extra row and scrolls beyond that. The base grid itself never scrolls.
UCLASS(Blueprintable)
class KBS_API UTeamTable : public UUserWidget
{
	GENERATED_BODY()

public:
	// Forwards right-clicks of its slots
	FOnUnitDetailsRequested OnDetailsRequested;

	// Must be called before SetTeam
	void SetStyle(const UHudVisualDefinition* InHudVisual);

	// Units in team order
	void SetTeam(const TArray<TObjectPtr<UUnitViewModel>>& Units);

	// Appends a unit added after SetTeam (summon)
	void AddUnit(UUnitViewModel* Unit);

	void Clear();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// Fixed deployable-area-sized frame around the base grid
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<USizeBox> BaseFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UUniformGridPanel> BaseGrid;

	// Frame of the scrollable summon rows below the base grid, collapsed while there are no summons
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<USizeBox> SummonFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UUniformGridPanel> SummonGrid;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<UUnitTeamSlot> SlotClass;

	// Grid cell size including the padding
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	FVector2D SlotSize = FVector2D(72.0, 82.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Layout")
	FMargin SlotPadding = FMargin(2.0f);

private:
	void AddSlot(UUnitViewModel* Unit);
	void ApplyFrameSizes();
	void HandleDetailsRequested(UUnitViewModel* Unit);

	UPROPERTY(Transient)
	TObjectPtr<const UHudVisualDefinition> HudVisual = nullptr;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UUnitTeamSlot>> Slots;

	// A grid row is one lane of the deployable area, a column is a rank
	static constexpr int32 ColumnsPerRow = FGridConstants::TeamRanks;
	static constexpr int32 BaseRows = FGridConstants::TeamLanes;
	static constexpr int32 ExtraRows = FGridConstants::SummonOverflowRows;
	static constexpr int32 BaseSlotCount = ColumnsPerRow * BaseRows;
};
