#include "UI/Tactical/Controller/TacticalGameController.h"
#include "UI/Tactical/Controller/TacCursorPicker.h"
#include "UI/Tactical/HUD/TacticalHUD.h"
#include "UI/Tactical/ViewModels/TacHudViewModelSubsystem.h"
#include "UI/Tactical/Camera/TacticalCameraPawn.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacSubsystemControl.h"
#include "GameMechanics/Tactical/Grid/Subsystems/TacTurnSubsystem.h"
#include "GameMechanics/Units/Unit.h"
#include "Blueprint/UserWidget.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

ATacticalGameController::ATacticalGameController()
{
	CursorPicker = CreateDefaultSubobject<UTacCursorPicker>(TEXT("CursorPicker"));
}

void ATacticalGameController::BeginPlay()
{
	Super::BeginPlay();

	checkf(InputMapping, TEXT("InputMapping is not set in controller Blueprint"));
	// Above the project-wide default contexts, so tactical controls win shared keys.
	ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer())->AddMappingContext(InputMapping, 1);

	// The level may be opened directly, without the picker having set these up.
	bShowMouseCursor = true;
	SetInputMode(FInputModeGameAndUI());

	HudViewModels = GetWorld()->GetSubsystem<UTacHudViewModelSubsystem>();
	checkf(HudViewModels, TEXT("ATacticalGameController: no UTacHudViewModelSubsystem"));

	UTacSubsystemControl* Control = GetWorld()->GetSubsystem<UTacSubsystemControl>();
	if (Control->IsReadyForStart())
	{
		OnSubsystemInitComplete();
	}
	else
	{
		Control->ReadyForStart.AddDynamic(this, &ATacticalGameController::OnSubsystemInitComplete);
	}
}

void ATacticalGameController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// The pivot carries the camera yaw only, so zoom and pitch leave the volume alone.
	SetAudioListenerOverride(GetCameraPawn()->GetRootComponent(), FVector::ZeroVector, FRotator::ZeroRotator);
}

void ATacticalGameController::SetupInputComponent()
{
	Super::SetupInputComponent();

	checkf(SelectAction && CameraMoveAction && CameraZoomAction && CameraRotateHoldAction && CameraDragHoldAction
	       && CameraToggleProjectionAction,
	       TEXT("Input actions are not set in controller Blueprint"));

	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(InputComponent);
	// Select fires on release.
	Input->BindAction(SelectAction, ETriggerEvent::Completed, this, &ATacticalGameController::HandleSelect);
	Input->BindAction(CameraMoveAction, ETriggerEvent::Triggered, this, &ATacticalGameController::HandleCameraMove);
	Input->BindAction(CameraZoomAction, ETriggerEvent::Triggered, this, &ATacticalGameController::HandleCameraZoom);
	Input->BindAction(CameraRotateHoldAction, ETriggerEvent::Started, this, &ATacticalGameController::HandleRotateHold);
	Input->BindAction(CameraRotateHoldAction, ETriggerEvent::Completed, this, &ATacticalGameController::HandleRotateHold);
	Input->BindAction(CameraRotateHoldAction, ETriggerEvent::Canceled, this, &ATacticalGameController::HandleRotateHold);
	Input->BindAction(CameraDragHoldAction, ETriggerEvent::Started, this, &ATacticalGameController::HandleDragHold);
	Input->BindAction(CameraDragHoldAction, ETriggerEvent::Completed, this, &ATacticalGameController::HandleDragHold);
	Input->BindAction(CameraDragHoldAction, ETriggerEvent::Canceled, this, &ATacticalGameController::HandleDragHold);
	Input->BindAction(CameraToggleProjectionAction, ETriggerEvent::Started, this,
	                  &ATacticalGameController::HandleToggleProjection);
}

void ATacticalGameController::FlushPressedKeys()
{
	Super::FlushPressedKeys();
	// A flushed hold never reports its release, e.g. when a popup takes the input.
	bRotatingCamera = false;
	bDraggingCamera = false;
}

UKbsHUD* ATacticalGameController::GetHud() const
{
	return TacticalHUD;
}

void ATacticalGameController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	ApplyMouseCamera();

	if (!TacticalHUD)
	{
		return;
	}

	AUnit* NewHovered = CursorPicker->FindUnitUnderCursor();
	if (NewHovered && NewHovered != LastHoveredUnit)
	{
		LastHoveredUnit = NewHovered;
		HudViewModels->SetHoveredUnit(NewHovered);
	}
}

void ATacticalGameController::HandleSelect()
{
	UTacTurnSubsystem* TurnSubsystem = GetWorld()->GetSubsystem<UTacTurnSubsystem>();
	FTacCoordinates Cell;
	if (CursorPicker->FindCellUnderCursor(TurnSubsystem->GetSelectableCells(), Cell))
	{
		TurnSubsystem->CellClicked(Cell);
	}
}

void ATacticalGameController::HandleCameraMove(const FInputActionValue& Value)
{
	ATacticalCameraPawn* CameraPawn = GetCameraPawn();
	CameraPawn->Move(Value.Get<FVector2D>() * CameraPawn->GetKeyboardMoveSpeed() * GetWorld()->GetDeltaSeconds());
}

void ATacticalGameController::HandleCameraZoom(const FInputActionValue& Value)
{
	GetCameraPawn()->Zoom(Value.Get<float>());
}

void ATacticalGameController::HandleRotateHold(const FInputActionValue& Value)
{
	bRotatingCamera = Value.Get<bool>();
}

void ATacticalGameController::HandleDragHold(const FInputActionValue& Value)
{
	bDraggingCamera = Value.Get<bool>();
}

void ATacticalGameController::HandleToggleProjection()
{
	GetCameraPawn()->ToggleProjection();
}

void ATacticalGameController::ApplyMouseCamera()
{
	if (!bRotatingCamera && !bDraggingCamera)
	{
		return;
	}

	float DeltaX = 0.f;
	float DeltaY = 0.f;
	GetInputMouseDelta(DeltaX, DeltaY);

	ATacticalCameraPawn* CameraPawn = GetCameraPawn();
	if (bRotatingCamera)
	{
		CameraPawn->Rotate(DeltaX * CameraPawn->GetRotationSpeed(), DeltaY * CameraPawn->GetRotationSpeed());
	}
	else
	{
		CameraPawn->Move(FVector2D(DeltaX, DeltaY) * CameraPawn->GetDragMoveSpeed());
	}
}

ATacticalCameraPawn* ATacticalGameController::GetCameraPawn() const
{
	return CastChecked<ATacticalCameraPawn>(GetPawn());
}

void ATacticalGameController::OnSubsystemInitComplete()
{
	checkf(TacticalHUDClass, TEXT("TacticalHUDClass is not set in controller Blueprint"));
	TacticalHUD = CreateWidget<UTacticalHUD>(this, TacticalHUDClass);
	if (TacticalHUD)
	{
		TacticalHUD->AddToViewport();
	}
}
