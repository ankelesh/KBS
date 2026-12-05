#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TacticalCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;

// Defaults for the camera limits; each is still overridable per Blueprint under "Camera|Limits".
namespace TacticalCameraLimits
{
	inline constexpr float MinArmLength = 100.f;
	inline constexpr float MaxArmLength = 2200.f;
	inline constexpr float MinPitch = -70.f;
	inline constexpr float MaxPitch = -35.f;
	// Same visible range as the arm limits at the default 90 degree FOV (width = 2 * arm length).
	inline constexpr float MinOrthoWidth = 600.f;
	inline constexpr float MaxOrthoWidth = 4400.f;
}

UCLASS()
class KBS_API ATacticalCameraPawn : public APawn
{
	GENERATED_BODY()

public:
	ATacticalCameraPawn();

	// X is right, Y is forward, in world units relative to the camera yaw.
	void Move(const FVector2D& Offset);
	void Rotate(float YawDelta, float PitchDelta);
	// Positive steps zoom in.
	void Zoom(float Steps);

	// Switching keeps the apparent zoom level.
	void SetOrthographic(bool bOrthographic);
	void ToggleProjection() { SetOrthographic(!IsOrthographic()); }
	bool IsOrthographic() const;

	float GetKeyboardMoveSpeed() const { return KeyboardMoveSpeed; }
	float GetDragMoveSpeed() const { return DragMoveSpeed; }
	float GetRotationSpeed() const { return RotationSpeed; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(EditAnywhere, Category = "Camera|Speed")
	float KeyboardMoveSpeed = 1200.f;

	// World units per unit of mouse delta.
	UPROPERTY(EditAnywhere, Category = "Camera|Speed")
	float DragMoveSpeed = 20.f;

	// Degrees per unit of mouse delta.
	UPROPERTY(EditAnywhere, Category = "Camera|Speed")
	float RotationSpeed = 7.5f;

	// Per zoom step, in arm length (perspective).
	UPROPERTY(EditAnywhere, Category = "Camera|Speed")
	float ZoomStep = 100.f;

	// Per zoom step, in view width (orthographic).
	UPROPERTY(EditAnywhere, Category = "Camera|Speed")
	float OrthoZoomStep = 200.f;

	UPROPERTY(EditAnywhere, Category = "Camera|Projection")
	bool bStartOrthographic = false;

	UPROPERTY(EditAnywhere, Category = "Camera|Limits")
	FFloatInterval ArmLengthLimits{TacticalCameraLimits::MinArmLength, TacticalCameraLimits::MaxArmLength};

	UPROPERTY(EditAnywhere, Category = "Camera|Limits")
	FFloatInterval OrthoWidthLimits{TacticalCameraLimits::MinOrthoWidth, TacticalCameraLimits::MaxOrthoWidth};

	UPROPERTY(EditAnywhere, Category = "Camera|Limits")
	FFloatInterval PitchLimits{TacticalCameraLimits::MinPitch, TacticalCameraLimits::MaxPitch};

	// How far the camera may travel from where it started, on each world axis.
	UPROPERTY(EditAnywhere, Category = "Camera|Limits")
	float MoveHalfExtent = 800.f;

private:
	// View width at the pivot distance for one unit of arm length, from the camera FOV.
	float GetWidthPerArmLength() const;

	FVector HomeLocation = FVector::ZeroVector;
};
