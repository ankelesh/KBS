#include "UI/Tactical/Camera/TacticalCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"

ATacticalCameraPawn::ATacticalCameraPawn()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 600.f;
	SpringArm->SetRelativeRotation(FRotator(-45.f, 0.f, 0.f));
	SpringArm->bDoCollisionTest = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("TacCamera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	// Auto planes follow the view width, which clips the grid when zoomed out; the arm keeps the scene in range.
	Camera->bAutoCalculateOrthoPlanes = false;
	Camera->OrthoNearClipPlane = 1.f;
	Camera->OrthoFarClipPlane = 10000.f;

	bUseControllerRotationYaw = false;
}

void ATacticalCameraPawn::BeginPlay()
{
	Super::BeginPlay();
	HomeLocation = GetActorLocation();
	if (bStartOrthographic)
	{
		SetOrthographic(true);
	}
}

bool ATacticalCameraPawn::IsOrthographic() const
{
	return Camera->ProjectionMode == ECameraProjectionMode::Orthographic;
}

float ATacticalCameraPawn::GetWidthPerArmLength() const
{
	return 2.f * FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView * 0.5f));
}

void ATacticalCameraPawn::SetOrthographic(bool bOrthographic)
{
	if (bOrthographic == IsOrthographic())
	{
		return;
	}

	if (bOrthographic)
	{
		const float Width = SpringArm->TargetArmLength * GetWidthPerArmLength();
		Camera->SetProjectionMode(ECameraProjectionMode::Orthographic);
		Camera->SetOrthoWidth(FMath::Clamp(Width, OrthoWidthLimits.Min, OrthoWidthLimits.Max));
	}
	else
	{
		const float ArmLength = Camera->OrthoWidth / GetWidthPerArmLength();
		Camera->SetProjectionMode(ECameraProjectionMode::Perspective);
		SpringArm->TargetArmLength = FMath::Clamp(ArmLength, ArmLengthLimits.Min, ArmLengthLimits.Max);
	}
}

void ATacticalCameraPawn::Move(const FVector2D& Offset)
{
	FVector Location = GetActorLocation()
		+ GetActorRightVector().GetSafeNormal2D() * Offset.X
		+ GetActorForwardVector().GetSafeNormal2D() * Offset.Y;
	Location.X = FMath::Clamp(Location.X, HomeLocation.X - MoveHalfExtent, HomeLocation.X + MoveHalfExtent);
	Location.Y = FMath::Clamp(Location.Y, HomeLocation.Y - MoveHalfExtent, HomeLocation.Y + MoveHalfExtent);
	SetActorLocation(Location);
}

void ATacticalCameraPawn::Rotate(float YawDelta, float PitchDelta)
{
	AddActorWorldRotation(FRotator(0.f, YawDelta, 0.f));

	FRotator ArmRotation = SpringArm->GetRelativeRotation();
	ArmRotation.Pitch = FMath::Clamp(ArmRotation.Pitch + PitchDelta, PitchLimits.Min, PitchLimits.Max);
	SpringArm->SetRelativeRotation(ArmRotation);
}

void ATacticalCameraPawn::Zoom(float Steps)
{
	if (IsOrthographic())
	{
		Camera->SetOrthoWidth(FMath::Clamp(Camera->OrthoWidth - Steps * OrthoZoomStep,
		                                   OrthoWidthLimits.Min, OrthoWidthLimits.Max));
		return;
	}
	SpringArm->TargetArmLength = FMath::Clamp(SpringArm->TargetArmLength - Steps * ZoomStep,
	                                          ArmLengthLimits.Min, ArmLengthLimits.Max);
}
