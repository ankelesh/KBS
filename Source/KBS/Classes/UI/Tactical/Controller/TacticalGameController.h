#pragma once
#include "UI/Common/Controller/KbsBaseController.h"
#include "TacticalGameController.generated.h"

class UTacticalHUD;
class UTacHudViewModelSubsystem;
class UTacGridSubsystem;
class AUnit;
class UTacCursorPicker;
class ATacticalCameraPawn;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class KBS_API ATacticalGameController : public AKbsBaseController
{
	GENERATED_BODY()

public:
	ATacticalGameController();

	UTacticalHUD* GetTacticalHUD() const { return TacticalHUD; }

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupInputComponent() override;
	virtual void FlushPressedKeys() override;
	virtual UKbsHUD* GetHud() const override;

	UPROPERTY(VisibleAnywhere, Category = "Input")
	TObjectPtr<UTacCursorPicker> CursorPicker;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "HUD")
	TSubclassOf<UTacticalHUD> TacticalHUDClass;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SelectAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraMoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraZoomAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraRotateHoldAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraDragHoldAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CameraToggleProjectionAction;

private:
	UFUNCTION()
	void OnSubsystemInitComplete();

	void HandleSelect();
	void HandleCameraMove(const FInputActionValue& Value);
	void HandleCameraZoom(const FInputActionValue& Value);
	void HandleRotateHold(const FInputActionValue& Value);
	void HandleDragHold(const FInputActionValue& Value);
	void HandleToggleProjection();
	void ApplyMouseCamera();
	ATacticalCameraPawn* GetCameraPawn() const;

	UPROPERTY(Transient)
	TObjectPtr<UTacticalHUD> TacticalHUD;

	UPROPERTY(Transient)
	TObjectPtr<UTacHudViewModelSubsystem> HudViewModels;

	UPROPERTY(Transient)
	TObjectPtr<AUnit> LastHoveredUnit;

	bool bRotatingCamera = false;
	bool bDraggingCamera = false;
};
