#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ArmourTypes.h"
#include "ArmourShieldWidget.generated.h"

class UImage;
class UMaterialInstanceDynamic;

// One armour shield. Empty shields are hidden but keep their layout space.
// Dumb view: SetStyle once, ApplySetup on every refresh.
UCLASS(Blueprintable)
class KBS_API UArmourShieldWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Armour Shield")
	void Configure(const FArmourStyle& Style, const FDamageSourceColors& Colors, const FArmourConfig& Config);

	UFUNCTION(BlueprintCallable, Category = "Armour Shield")
	void ApplySetup(const FArmourShieldSetup& Setup);

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> ShieldImage;

private:
	int32 ArmourToQuarters(int32 ArmourPercent) const;

	UPROPERTY(Transient)
	TArray<int32> QuarterThresholds;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ShieldMaterial;

	UPROPERTY(Transient)
	TMap<EDamageSource, FLinearColor> SourceColors;
};
