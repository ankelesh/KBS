#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/Widgets/EffectBadgeSetup.h"
#include "WeaponSlot.generated.h"


class UTextBlock;
class UHorizontalBox;
struct FWeaponDetailsView;

// Display widget for weapon information
// Shows weapon name, damage, damage types, and effects
UCLASS(Blueprintable)
class KBS_API UWeaponSlot : public UUserWidget
{
	GENERATED_BODY()

public:
	// Look of the effect badges; must precede ApplySetup when the weapon has effects
	void SetStyle(const FEffectSlotStyle& NewEffectStyle) { EffectStyle = NewEffectStyle; }

	void ApplySetup(const FWeaponDetailsView& Weapon);

protected:
	// UI Components
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* WeaponNameText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* DamageText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* DamageTypesText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UTextBlock* TargetTypeText;

	// Container for effect icons (optional)
	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	class UHorizontalBox* EffectIconList;

	// Widget class for effect icons
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Widget Classes")
	TSubclassOf<class UBattleEffectSlotSnapshot> EffectSlotClass;

private:
	UPROPERTY(Transient)
	FEffectSlotStyle EffectStyle;

	// Store created effect slots for cleanup
	UPROPERTY(Transient)
	TArray<TObjectPtr<class UBattleEffectSlotSnapshot>> CreatedEffectSlots;
};
