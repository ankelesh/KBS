#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ArmourTypes.h"
#include "ArmourRowWidget.generated.h"

class UHorizontalBox;
class UArmourShieldWidget;

// Row of armour shields, one per FArmourConfig::SlotOrder entry. Setups are expected in the same order.
UCLASS(Blueprintable)
class KBS_API UArmourRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// Creates one shield per slot
	UFUNCTION(BlueprintCallable, Category = "Armour Row")
	void Configure(const FArmourStyle& Style, const FDamageSourceColors& Colors, const FArmourConfig& Config);

	UFUNCTION(BlueprintCallable, Category = "Armour Row")
	void ApplySetup(const TArray<FArmourShieldSetup>& Setups);

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UHorizontalBox> ShieldContainer;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Armour Row")
	TSubclassOf<UArmourShieldWidget> ShieldClass;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UArmourShieldWidget>> Shields;

	UPROPERTY(Transient)
	TArray<EDamageSource> SlotOrder;
};
