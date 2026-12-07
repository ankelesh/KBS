#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WeaponBadgeTypes.h"
#include "WeaponBadgeWidget.generated.h"

class UImage;
class UTextBlock;
class UMaterialInstanceDynamic;

// Weapon badge: "[damage] target" over a damage-source colour fill. Dumb view.
UCLASS(Blueprintable)
class KBS_API UWeaponBadgeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Weapon Badge")
	// DamageSourceColors: shared palette, FArmourStyle::SourceColors
	void SetStyle(const FWeaponBadgeStyle& NewStyle, const TMap<EDamageSource, FLinearColor>& DamageSourceColors);

	UFUNCTION(BlueprintCallable, Category = "Weapon Badge")
	void ApplySetup(const FWeaponBadgeSetup& Setup);

protected:
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UImage> BackgroundImage;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GradientMaterial;

	UPROPERTY(Transient)
	TMap<ETargetReach, FText> TargetLabels;

	UPROPERTY(Transient)
	TMap<EDamageSource, FLinearColor> SourceColors;
};
