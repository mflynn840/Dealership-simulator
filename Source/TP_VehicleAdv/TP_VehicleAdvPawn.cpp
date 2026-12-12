// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "TP_VehicleAdvPawn.h"
#include "TP_VehicleAdvWheelFront.h"
#include "TP_VehicleAdvWheelRear.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "TP_VehicleAdv.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Math/RotationMatrix.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "VehiclePawn"

ATP_VehicleAdvPawn::ATP_VehicleAdvPawn()
{
	// construct the front camera boom
	FrontSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Front Spring Arm"));
	FrontSpringArm->SetupAttachment(GetMesh());
	FrontSpringArm->TargetArmLength = 0.0f;
	FrontSpringArm->bDoCollisionTest = false;
	FrontSpringArm->bEnableCameraRotationLag = true;
	FrontSpringArm->CameraRotationLagSpeed = 15.0f;
	FrontSpringArm->SetRelativeLocation(FVector(30.0f, 0.0f, 120.0f));

	FrontCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Front Camera"));
	FrontCamera->SetupAttachment(FrontSpringArm);
	FrontCamera->bAutoActivate = false;

	// construct the back camera boom
	BackSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Back Spring Arm"));
	BackSpringArm->SetupAttachment(GetMesh());
	BackSpringArm->TargetArmLength = 500.0f;
	BackSpringArm->SocketOffset.Z = 150.0f;
	BackSpringArm->bDoCollisionTest = false;
	BackSpringArm->bEnableCameraLag = true;
	BackSpringArm->bInheritPitch = false;
	BackSpringArm->bInheritRoll = false;
	BackSpringArm->bEnableCameraRotationLag = true;
	BackSpringArm->CameraRotationLagSpeed = 4.0f;
	BackSpringArm->CameraLagMaxDistance = 50.0f;

	BackCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Back Camera"));
	BackCamera->SetupAttachment(BackSpringArm);
	BackCamera->SetFieldOfView(92.0f);

	// Motion blur is disabled for both camera modes. Speed is communicated through camera
	// framing and real scene movement so the HUD's displayed speed remains trustworthy.
	for (UCameraComponent* Camera : {FrontCamera, BackCamera})
	{
		Camera->PostProcessSettings.bOverride_MotionBlurAmount = true;
		Camera->PostProcessSettings.MotionBlurAmount = 0.0f;
		Camera->PostProcessBlendWeight = 1.0f;
	}

	DriverSeat = CreateDefaultSubobject<UVehicleSeatComponent>(TEXT("DriverSeat"));

	SteeringWheelVisual = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("SteeringWheelVisual"));
	SteeringWheelVisual->SetupAttachment(GetMesh());
	SteeringWheelVisual->SetRelativeLocation(FVector(25.0f, -30.0f, 95.0f));
	SteeringWheelVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SteeringWheelVisual->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SteeringWheelCylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (SteeringWheelCylinder.Succeeded())
	{
		SteeringWheelVisual->SetStaticMesh(SteeringWheelCylinder.Object);

		constexpr int32 RimSegments = 16;
		constexpr float RimRadius = 30.0f;
		for (int32 Index = 0; Index < RimSegments; ++Index)
		{
			const float Angle = 2.0f * PI * static_cast<float>(Index) / static_cast<float>(RimSegments);
			const FVector Radial(0.0f, FMath::Cos(Angle), FMath::Sin(Angle));
			const FVector Tangent(0.0f, -FMath::Sin(Angle), FMath::Cos(Angle));
			const FTransform SegmentTransform(
				FRotationMatrix::MakeFromZ(Tangent).Rotator(),
				Radial * RimRadius,
				FVector(0.075f, 0.075f, 0.125f));
			SteeringWheelVisual->AddInstance(SegmentTransform);
		}

		for (int32 Index = 0; Index < 3; ++Index)
		{
			const float Angle = 2.0f * PI * static_cast<float>(Index) / 3.0f;
			const FVector Radial(0.0f, FMath::Cos(Angle), FMath::Sin(Angle));
			const FTransform SpokeTransform(
				FRotationMatrix::MakeFromZ(Radial).Rotator(),
				Radial * 15.0f,
				FVector(0.04f, 0.04f, 0.30f));
			SteeringWheelVisual->AddInstance(SpokeTransform);
		}

		const FTransform HubTransform(
			FRotationMatrix::MakeFromZ(FVector(1.0f, 0.0f, 0.0f)).Rotator(),
			FVector::ZeroVector,
			FVector(0.07f, 0.07f, 0.045f));
		SteeringWheelVisual->AddInstance(HubTransform);

		static ConstructorHelpers::FObjectFinder<UMaterialInterface> SteeringWheelMaterial(TEXT("/Game/Vehicles/OffroadCar/Materials/MI_OffroadCar_Seats.MI_OffroadCar_Seats"));
		if (SteeringWheelMaterial.Succeeded())
		{
			SteeringWheelVisual->SetMaterial(0, SteeringWheelMaterial.Object);
		}
	}

	// Configure the car mesh
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetCollisionProfileName(FName("Vehicle"));

	// get the Chaos Wheeled movement component
	ChaosVehicleMovement = CastChecked<UChaosWheeledVehicleMovementComponent>(GetVehicleMovement());
	ChaosVehicleMovement->bReverseAsBrake = true;
	ChaosVehicleMovement->bThrottleAsBrake = true;
	ChaosVehicleMovement->TransmissionSetup.bUseAutomaticGears = true;
	ChaosVehicleMovement->TransmissionSetup.bUseAutoReverse = true;

}

void ATP_VehicleAdvPawn::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// steering 
		EnhancedInputComponent->BindAction(SteeringAction, ETriggerEvent::Triggered, this, &ATP_VehicleAdvPawn::Steering);
		EnhancedInputComponent->BindAction(SteeringAction, ETriggerEvent::Completed, this, &ATP_VehicleAdvPawn::Steering);

		// throttle 
		EnhancedInputComponent->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &ATP_VehicleAdvPawn::Throttle);
		EnhancedInputComponent->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &ATP_VehicleAdvPawn::Throttle);

		// break 
		EnhancedInputComponent->BindAction(BrakeAction, ETriggerEvent::Triggered, this, &ATP_VehicleAdvPawn::Brake);
		EnhancedInputComponent->BindAction(BrakeAction, ETriggerEvent::Started, this, &ATP_VehicleAdvPawn::StartBrake);
		EnhancedInputComponent->BindAction(BrakeAction, ETriggerEvent::Completed, this, &ATP_VehicleAdvPawn::StopBrake);

		// handbrake 
		EnhancedInputComponent->BindAction(HandbrakeAction, ETriggerEvent::Started, this, &ATP_VehicleAdvPawn::StartHandbrake);
		EnhancedInputComponent->BindAction(HandbrakeAction, ETriggerEvent::Completed, this, &ATP_VehicleAdvPawn::StopHandbrake);

		// look around 
		EnhancedInputComponent->BindAction(LookAroundAction, ETriggerEvent::Triggered, this, &ATP_VehicleAdvPawn::LookAround);

		// reset the vehicle 
		EnhancedInputComponent->BindAction(ResetVehicleAction, ETriggerEvent::Triggered, this, &ATP_VehicleAdvPawn::ResetVehicle);
	}
	else
	{
		UE_LOG(LogTP_VehicleAdv, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ATP_VehicleAdvPawn::BeginPlay()
{
	Super::BeginPlay();

	// Vehicles placed in the sandbox start secured. The first drive input releases
	// the parking lock and selects a direction explicitly.
	ChaosVehicleMovement->SetUseAutomaticGears(true);
	ChaosVehicleMovement->SetThrottleInput(0.0f);
	ChaosVehicleMovement->SetBrakeInput(0.0f);
	ChaosVehicleMovement->SetHandbrakeInput(true);
	ChaosVehicleMovement->SetTargetGear(0, true);
	ChaosVehicleMovement->SetParked(true);

	// set up the flipped check timer
	GetWorld()->GetTimerManager().SetTimer(FlipCheckTimer, this, &ATP_VehicleAdvPawn::FlippedCheck, FlipCheckTime, true);
}

void ATP_VehicleAdvPawn::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	// clear the flipped check timer
	GetWorld()->GetTimerManager().ClearTimer(FlipCheckTimer);

	Super::EndPlay(EndPlayReason);
}

void ATP_VehicleAdvPawn::Tick(float Delta)
{
	Super::Tick(Delta);

	// add some angular damping if the vehicle is in midair
	bool bMovingOnGround = ChaosVehicleMovement->IsMovingOnGround();
	GetMesh()->SetAngularDamping(bMovingOnGround ? 0.0f : 3.0f);

	UpdateChaseCameraAlignment(ChaosVehicleMovement->GetForwardSpeed(), Delta);

	const float SpeedKmh = FMath::Abs(ChaosVehicleMovement->GetForwardSpeed()) * 0.036f;
	UpdateSpeedPresentation(SpeedKmh);
	SteeringWheelVisual->SetRelativeRotation(FRotator(0.0f, 0.0f, -ChaosVehicleMovement->GetSteeringInput() * 240.0f));
}

void ATP_VehicleAdvPawn::UpdateSpeedPresentation(const float SpeedKmh)
{
	const float SpeedAlpha = FMath::Clamp(SpeedKmh / 100.0f, 0.0f, 1.0f);
	BackCamera->SetFieldOfView(FMath::Lerp(92.0f, 110.0f, SpeedAlpha));
	FrontCamera->SetFieldOfView(FMath::Lerp(90.0f, 99.0f, SpeedAlpha));
	BackSpringArm->CameraLagSpeed = FMath::Lerp(10.0f, 5.0f, SpeedAlpha);
	BackSpringArm->CameraRotationLagSpeed = FMath::Lerp(5.0f, 2.5f, SpeedAlpha);
}

void ATP_VehicleAdvPawn::UpdateChaseCameraAlignment(const float ForwardSpeedCmPerSecond, const float DeltaSeconds)
{
	if (ForwardSpeedCmPerSecond <= 30.0f)
	{
		return;
	}

	const float CameraYaw = FMath::FInterpTo(BackSpringArm->GetRelativeRotation().Yaw, 0.0f, DeltaSeconds, 1.0f);
	BackSpringArm->SetRelativeRotation(FRotator(0.0f, CameraYaw, 0.0f));
}

void ATP_VehicleAdvPawn::Steering(const FInputActionValue& Value)
{
	// route the input
	DoSteering(Value.Get<float>());
}

void ATP_VehicleAdvPawn::Throttle(const FInputActionValue& Value)
{
	// route the input
	DoThrottle(Value.Get<float>());
}

void ATP_VehicleAdvPawn::Brake(const FInputActionValue& Value)
{
	// route the input
	DoBrake(Value.Get<float>());
}

void ATP_VehicleAdvPawn::StartBrake(const FInputActionValue& Value)
{
	// route the input
	DoBrakeStart();
}

void ATP_VehicleAdvPawn::StopBrake(const FInputActionValue& Value)
{
	// route the input
	DoBrakeStop();
}

void ATP_VehicleAdvPawn::StartHandbrake(const FInputActionValue& Value)
{
	// route the input
	DoHandbrakeStart();
}

void ATP_VehicleAdvPawn::StopHandbrake(const FInputActionValue& Value)
{
	// route the input
	DoHandbrakeStop();
}

void ATP_VehicleAdvPawn::LookAround(const FInputActionValue& Value)
{
	// route the input
	DoLookAround(Value.Get<float>());
}

void ATP_VehicleAdvPawn::ToggleCamera(const FInputActionValue& Value)
{
	// route the input
	DoToggleCamera();
}

void ATP_VehicleAdvPawn::ResetVehicle(const FInputActionValue& Value)
{
	// route the input
	DoResetVehicle();
}

void ATP_VehicleAdvPawn::DoSteering(float SteeringValue)
{
	// add the input
	ChaosVehicleMovement->SetSteeringInput(SteeringValue);
}

void ATP_VehicleAdvPawn::DoThrottle(float ThrottleValue)
{
	const float DriveInput = FMath::Clamp(ThrottleValue, 0.0f, 1.0f);
	if (DriveInput > KINDA_SMALL_NUMBER)
	{
		ChaosVehicleMovement->SetParked(false);
		ChaosVehicleMovement->SetHandbrakeInput(false);
	}
	ChaosVehicleMovement->SetBrakeInput(0.0f);
	ChaosVehicleMovement->SetThrottleInput(DriveInput);
}

void ATP_VehicleAdvPawn::DoBrake(float BrakeValue)
{
	const float ReverseInput = FMath::Clamp(BrakeValue, 0.0f, 1.0f);
	if (ReverseInput <= KINDA_SMALL_NUMBER)
	{
		ChaosVehicleMovement->SetThrottleInput(0.0f);
		ChaosVehicleMovement->SetBrakeInput(0.0f);
		return;
	}
	if (ReverseInput > KINDA_SMALL_NUMBER)
	{
		ChaosVehicleMovement->SetParked(false);
		ChaosVehicleMovement->SetHandbrakeInput(false);
	}
	// Do not request a gear directly here. Chaos interprets the active brake input
	// according to bReverseAsBrake and selects reverse after speed reaches its
	// configured wrong-direction threshold.
	ChaosVehicleMovement->SetThrottleInput(0.0f);
	ChaosVehicleMovement->SetBrakeInput(ReverseInput);
}

void ATP_VehicleAdvPawn::DoBrakeStart()
{
	// call the Blueprint hook for the brake lights
	BrakeLights(true);
}

void ATP_VehicleAdvPawn::DoBrakeStop()
{
	// call the Blueprint hook for the brake lights
	BrakeLights(false);

	// reset brake input to zero
	ChaosVehicleMovement->SetBrakeInput(0.0f);
	ChaosVehicleMovement->SetThrottleInput(0.0f);
}

void ATP_VehicleAdvPawn::DoHandbrakeStart()
{
	// add the input
	ChaosVehicleMovement->SetHandbrakeInput(true);

	// call the Blueprint hook for the break lights
	BrakeLights(true);
}

void ATP_VehicleAdvPawn::DoHandbrakeStop()
{
	// add the input
	ChaosVehicleMovement->SetHandbrakeInput(false);

	// call the Blueprint hook for the break lights
	BrakeLights(false);
}

void ATP_VehicleAdvPawn::DoLookAround(float YawDelta)
{
	// rotate the spring arm
	BackSpringArm->AddLocalRotation(FRotator(0.0f, YawDelta, 0.0f));
}

void ATP_VehicleAdvPawn::DoToggleCamera()
{
	// toggle the active camera flag
	bFrontCameraActive = !bFrontCameraActive;

	FrontCamera->SetActive(bFrontCameraActive);
	BackCamera->SetActive(!bFrontCameraActive);
}

void ATP_VehicleAdvPawn::DoResetVehicle()
{
	// reset to a location slightly above our current one
	FVector ResetLocation = GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);

	// reset to our yaw. Ignore pitch and roll
	FRotator ResetRotation = GetActorRotation();
	ResetRotation.Pitch = 0.0f;
	ResetRotation.Roll = 0.0f;

	// teleport the actor to the reset spot and reset physics
	SetActorTransform(FTransform(ResetRotation, ResetLocation, FVector::OneVector), false, nullptr, ETeleportType::TeleportPhysics);

	GetMesh()->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	GetMesh()->SetPhysicsLinearVelocity(FVector::ZeroVector);
}

void ATP_VehicleAdvPawn::FlippedCheck()
{
	// check the difference in angle between the mesh's up vector and world up
	const float UpDot = FVector::DotProduct(FVector::UpVector, GetMesh()->GetUpVector());

	if (UpDot < FlipCheckMinDot)
	{
		// is this the second time we've checked that the vehicle is still flipped?
		if (bPreviousFlipCheck)
		{
			// reset the vehicle to upright
			DoResetVehicle();
		}
		
		// set the flipped check flag so the next check resets the car
		bPreviousFlipCheck = true;

	} else {

		// we're upright. reset the flipped check flag
		bPreviousFlipCheck = false;
	}
}

#undef LOCTEXT_NAMESPACE
