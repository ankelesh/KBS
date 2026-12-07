#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "PassiveAbilityViewModel.generated.h"

class UTexture2D;
class UUnitAbility;

// HUD state of one passive ability; ProcCount counts its triggers since bind
UCLASS()
class KBS_API UPassiveAbilityViewModel : public UMVVMViewModelBase
{
	GENERATED_BODY()

public:
	void Bind(UUnitAbility* InAbility);
	bool IsBoundTo(const UUnitAbility* InAbility) const { return Ability == InAbility; }

	// Fixed by the ability definition
	UTexture2D* GetIcon() const { return Icon; }
	const FText& GetTooltip() const { return Tooltip; }

	int32 GetProcCount() const { return ProcCount; }

private:
	void HandleTriggered();

	UPROPERTY()
	TObjectPtr<UUnitAbility> Ability;

	UPROPERTY()
	TObjectPtr<UTexture2D> Icon;
	FText Tooltip;

	UPROPERTY(FieldNotify, Getter)
	int32 ProcCount = 0;
};
