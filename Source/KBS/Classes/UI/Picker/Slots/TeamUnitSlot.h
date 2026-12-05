#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TeamUnitSlot.generated.h"

class UUnitDefinition;
class UTextBlock;
class UImage;
class UTeamGridPanel;

UCLASS(Blueprintable)
class KBS_API UTeamUnitSlot : public UUserWidget
{
	GENERATED_BODY()
public:
	void Setup(int32 InLane, int32 InRank, UTeamGridPanel* InParent);
	// bIsExtension marks the rear cell of a 2-cell unit
	void SetOccupied(const UUnitDefinition* Definition, bool bIsExtension);
	void SetEmpty();

protected:
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UTextBlock> UnitNameLabel;
	// Must be hit-testable: it is what receives drops and clicks
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UImage> SlotBackground;

	UPROPERTY(EditDefaultsOnly, Category = "Picker") FLinearColor EmptyColor = FLinearColor(0.02f, 0.02f, 0.025f);
	UPROPERTY(EditDefaultsOnly, Category = "Picker") FLinearColor OccupiedColor = FLinearColor(0.05f, 0.12f, 0.25f);
	UPROPERTY(EditDefaultsOnly, Category = "Picker") FLinearColor ExtensionColor = FLinearColor(0.03f, 0.06f, 0.12f);
	UPROPERTY(EditDefaultsOnly, Category = "Picker") FLinearColor DragHoverColor = FLinearColor(0.1f, 0.2f, 0.05f);

private:
	void SetRestingColor(const FLinearColor& Color);

	int32 Lane = 0;
	int32 Rank = 0;
	FLinearColor RestingColor;
	TWeakObjectPtr<UTeamGridPanel> ParentPanel;
};
