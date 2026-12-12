#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/Widgets/EffectBadgeSetup.h"
#include "BattleEffectSlotSnapshot.generated.h"

class UImage;
class UTextBlock;
class UBorder;

// Lightweight read-only display of a battle effect - no event binding
// Shows icon, duration, frame color, and tooltip only
UCLASS(Blueprintable)
class KBS_API UBattleEffectSlotSnapshot : public UUserWidget
{
	GENERATED_BODY()

public:
	// Must precede SetupFromBadge
	UFUNCTION(BlueprintCallable, Category = "Battle Effect Slot Snapshot")
	void SetStyle(const FEffectSlotStyle& NewStyle);

	// Setup from plain data (shared with medallion sockets)
	UFUNCTION(BlueprintCallable, Category = "Battle Effect Slot Snapshot")
	void SetupFromBadge(const FEffectBadgeSetup& Badge);

	// Clear and hide widget
	UFUNCTION(BlueprintCallable, Category = "Battle Effect Slot Snapshot")
	void Clear();

protected:
	// UI Components
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UBorder* EffectFrameBorder;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UImage* EffectIcon;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* DurationText;

private:
	UPROPERTY(Transient)
	FEffectSlotStyle Style;

	bool bStyled = false;
};
