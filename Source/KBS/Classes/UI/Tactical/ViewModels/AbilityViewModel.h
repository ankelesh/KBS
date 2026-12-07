#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "AbilityViewModel.generated.h"

class UTexture2D;
class UUnitAbility;
class UAbilityInventoryComponent;

USTRUCT()
struct FAbilityUsesView
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Remaining = 0;
	UPROPERTY()
	int32 Maximum = 0;
	// Only abilities with explicit uses show a counter
	UPROPERTY()
	bool bShown = false;

	bool operator==(const FAbilityUsesView&) const = default;
};

// HUD state of one active ability; the owning UUnitViewModel marks the equipped one
UCLASS()
class KBS_API UAbilityViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	// Availability is the inventory's: owner statuses plus the ability's own check
	void Bind(UUnitAbility* InAbility, const UAbilityInventoryComponent* InInventory);
	void Refresh();

	// Fixed by the ability definition
	const FString& GetName() const { return Name; }
	UTexture2D* GetIcon() const { return Icon; }
	const FString& GetDescription() const { return Description; }
	const FString& GetTargetingInfo() const { return TargetingInfo; }

	const FAbilityUsesView& GetUses() const { return Uses; }
	bool IsAvailable() const { return bAvailable; }
	bool IsEquipped() const { return bEquipped; }
	void SetEquipped(const bool bInEquipped) { UE_MVVM_SET_PROPERTY_VALUE(bEquipped, bInEquipped); }

private:
	UFUNCTION()
	void HandleAvailabilityChanged(const UUnitAbility* InAbility, bool bInAvailable);
	UFUNCTION()
	void HandleUsed(int32 UsesLeft, bool bInAvailable);

	// For UTacHudViewModelSubsystem::ResolveAbility only
	friend class UTacHudViewModelSubsystem;

	UPROPERTY()
	TObjectPtr<UUnitAbility> Ability;

	UPROPERTY()
	TObjectPtr<const UAbilityInventoryComponent> Inventory;

	FString Name;
	UPROPERTY()
	TObjectPtr<UTexture2D> Icon;
	FString Description;
	FString TargetingInfo;

	UPROPERTY(FieldNotify, Getter)
	FAbilityUsesView Uses;

	UPROPERTY(FieldNotify, Getter = IsAvailable)
	bool bAvailable = false;

	UPROPERTY(FieldNotify, Getter = IsEquipped, Setter = SetEquipped)
	bool bEquipped = false;
};
