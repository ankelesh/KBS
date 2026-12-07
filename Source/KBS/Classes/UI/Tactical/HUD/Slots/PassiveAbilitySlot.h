#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/Common/ViewModels/ViewModelBindings.h"
#include "PassiveAbilitySlot.generated.h"

class UImage;
class UPassiveAbilityViewModel;
class UWidgetAnimation;

// Icon of a passive ability with its tooltip
UCLASS(Blueprintable)
class KBS_API UPassiveAbilitySlot : public UUserWidget
{
	GENERATED_BODY()

public:
	// Icon and tooltip only (snapshots)
	void Show(const UPassiveAbilityViewModel& Passive);
	// Show, then plays ProcFlash on every later trigger
	void Follow(UPassiveAbilityViewModel& Passive);
	// Drops the followed VM; for slots being hidden
	void Unfollow();

protected:
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget))
	TObjectPtr<UImage> AbilityIcon;

	// Optional: a slot without it shows procs nowhere
	UPROPERTY(Transient, meta=(BindWidgetAnimOptional))
	TObjectPtr<UWidgetAnimation> ProcFlash;

private:
	void HandleProcCount();

	FViewModelBindings Bindings;

	UPROPERTY(Transient)
	TObjectPtr<const UPassiveAbilityViewModel> Followed;

	int32 ShownProcCount = 0;
};
