#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UnitRosterPanel.generated.h"

class UUnitDefinition;
class UUnitRosterSlot;
class UScrollBox;

UCLASS(Blueprintable)
class KBS_API UUnitRosterPanel : public UUserWidget
{
	GENERATED_BODY()
public:
	// Optional hand-picked roster. Empty means every UnitDefinition known to the AssetManager.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Roster")
	TArray<TObjectPtr<UUnitDefinition>> UnitRoster;

	DECLARE_DELEGATE_OneParam(FOnUnitInfoRequested, UUnitDefinition*);
	FOnUnitInfoRequested OnUnitInfoRequested;

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidget)) TObjectPtr<UScrollBox> RosterScrollBox;
	UPROPERTY(EditDefaultsOnly, Category = "Roster") TSubclassOf<UUnitRosterSlot> SlotClass;

private:
	static TArray<UUnitDefinition*> LoadAllDefinitions();
};
