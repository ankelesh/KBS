#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UnitChargeSlot.generated.h"

class UImage;
class UTextBlock;
struct FUnitChargeView;
struct FHudTextStyle;

// Displays a single charge counter: icon, name + current value
UCLASS(Blueprintable)
class KBS_API UUnitChargeSlot : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FUnitChargeView& Charge, const FHudTextStyle& TextStyle);

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> ChargeIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> ChargeNameText;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> ChargeValueText;
};
