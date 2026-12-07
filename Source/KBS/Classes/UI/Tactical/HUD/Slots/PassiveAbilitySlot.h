#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PassiveAbilitySlot.generated.h"

struct FAbilityBadgeSetup;
class UImage;

// Icon of a passive ability with its tooltip
UCLASS(Blueprintable)
class KBS_API UPassiveAbilitySlot : public UUserWidget
{
	GENERATED_BODY()

public:
	void ApplySetup(const FAbilityBadgeSetup& Setup);

	// Hide for pooling/reuse
	void Clear();

protected:
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> AbilityIcon;
};
