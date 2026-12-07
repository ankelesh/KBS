#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ActiveAbilitySlotSnapshot.generated.h"

class UAbilityViewModel;
class UImage;
class UTexture2D;
class UTextBlock;

// Lightweight read-only display of an active ability - no event binding, no state tracking
// Shows icon, charges, and tooltip only
UCLASS(Blueprintable)
class KBS_API UActiveAbilitySlotSnapshot : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetupFromViewModel(const UAbilityViewModel* Ability);

	// Clear and hide widget
	UFUNCTION(BlueprintCallable, Category = "Ability Slot Snapshot")
	void Clear();

protected:
	// UI Components
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UImage* AbilityIcon;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* ChargesText;

private:
	void Show(UTexture2D* Icon, bool bShowUses, int32 Remaining, int32 Maximum, const FString& Name, const FString& Description, const FString& Targeting);
};
