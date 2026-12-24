// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "TP_VehicleAdvPawn.h"
#include "TP_VehicleAdvWheelFront.h"
#include "TP_VehicleAdvWheelRear.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/Character.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "ChaosVehicleWheel.h"
#include "TP_VehicleAdv.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "UObject/ConstructorHelpers.h"
#include "Math/RotationMatrix.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "VehiclePawn"

ATP_VehicleAdvPawn::ATP_VehicleAdvPawn()
{
	// Native vehicle subclasses (such as the project-owned cargo van) do not
	// inherit the input-action overrides from the starter-car Blueprint. Keep
	// the shared vehicle controls configured on the C++ base so every model
	// binds the same drive, camera, and reset actions.
	const auto LoadVehicleAction = [](const TCHAR* AssetPath) -> UInputAction*
	{
		ConstructorHelpers::FObjectFinder<UInputAction> Action(AssetPath);
		return Action.Succeeded() ? Action.Object.Get() : nullptr;
	};
	SteeringAction = LoadVehicleAction(TEXT("/Game/VehicleTemplate/Input/Actions/IA_Steering.IA_Steering"));
	ThrottleAction = LoadVehicleAction(TEXT("/Game/VehicleTemplate/Input/Actions/IA_Throttle.IA_Throttle"));
	BrakeAction = LoadVehicleAction(TEXT("/Game/VehicleTemplate/Input/Actions/IA_Brake.IA_Brake"));
	HandbrakeAction = LoadVehicleAction(TEXT("/Game/VehicleTemplate/Input/Actions/IA_Handbrake.IA_Handbrake"));
	LookAroundAction = LoadVehicleAction(TEXT("/Game/VehicleTemplate/Input/Actions/IA_LookAround.IA_LookAround"));
	ToggleCameraAction = LoadVehicleAction(TEXT("/Game/VehicleTemplate/Input/Actions/IA_ToggleCamera.IA_ToggleCamera"));
	ResetVehicleAction = LoadVehicleAction(TEXT("/Game/VehicleTemplate/Input/Actions/IA_Reset.IA_Reset"));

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
	BackSpringArm->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	BackSpringArm->SetRelativeRotation(FRotator(-12.0f, 0.0f, 0.0f));
	BackSpringArm->SocketOffset.Z = 80.0f;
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

	EngineAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineAudioComp"));
	EngineAudioComp->SetupAttachment(GetMesh());
	EngineAudioComp->bAutoActivate = false;

	TireAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("TireAudioComp"));
	TireAudioComp->SetupAttachment(GetMesh());
	TireAudioComp->bAutoActivate = false;

	SteeringWheelVisual = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("SteeringWheelVisual"));
	SteeringWheelVisual->SetupAttachment(GetMesh());
	SteeringWheelVisual->SetRelativeLocation(FVector(25.0f, -30.0f, 95.0f));
	SteeringWheelVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SteeringWheelVisual->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SteeringWheelCylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (SteeringWheelCylinder.Succeeded())
	{
		SteeringWheelVisual->SetStaticMesh(SteeringWheelCylinder.Object);

		static ConstructorHelpers::FObjectFinder<UMaterialInterface> SteeringWheelMaterial(TEXT("/Game/Vehicles/OffroadCar/Materials/MI_OffroadCar_Seats.MI_OffroadCar_Seats"));
		if (SteeringWheelMaterial.Succeeded())
		{
			SteeringWheelVisual->SetMaterial(0, SteeringWheelMaterial.Object);
		}
	}
	RebuildSteeringWheelGeometry();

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

void ATP_VehicleAdvPawn::PreRegisterAllComponents()
{
	Super::PreRegisterAllComponents();
	// Chaos creates its physics-side transmission while components register. Apply the
	// final model profile here, after derived constructors and Blueprint defaults have
	// configured the wheels/engine, but before Chaos snapshots the setup.
	ApplyAutomaticTransmissionProfile();
}

void ATP_VehicleAdvPawn::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyCockpitLayoutToVehicle();
	// Blueprint assets serialize inherited ISM instance arrays. Rebuild above from
	// the active cockpit profile so stale dimensions cannot return.
}

void ATP_VehicleAdvPawn::RebuildSteeringWheelGeometry()
{
	if (!SteeringWheelVisual || !SteeringWheelVisual->GetStaticMesh())
	{
		return;
	}

	SteeringWheelVisual->ClearInstances();
	constexpr int32 RimSegments = 24;
	constexpr float RimTubeRadiusCm = 1.5f;
	const float OutsideDiameterCm = DriverSeat
		? DriverSeat->CockpitLayout.SteeringWheelOutsideDiameterCm
		: SteeringWheelOutsideDiameterCm;
	const float RimRadius = OutsideDiameterCm * 0.5f - RimTubeRadiusCm;
	const FVector CylinderSize = SteeringWheelVisual->GetStaticMesh()->GetBoundingBox().GetSize();
	const float SegmentHalfAngle = PI / static_cast<float>(RimSegments);
	const float SegmentLength = 2.0f * RimRadius * FMath::Sin(SegmentHalfAngle);
	const float SegmentCenterRadius = RimRadius * FMath::Cos(SegmentHalfAngle);
	const FVector SegmentScale(
		2.0f * RimTubeRadiusCm / FMath::Max(CylinderSize.X, KINDA_SMALL_NUMBER),
		2.0f * RimTubeRadiusCm / FMath::Max(CylinderSize.Y, KINDA_SMALL_NUMBER),
		SegmentLength / FMath::Max(CylinderSize.Z, KINDA_SMALL_NUMBER));
	for (int32 Index = 0; Index < RimSegments; ++Index)
	{
		const float Angle = 2.0f * PI * static_cast<float>(Index) / static_cast<float>(RimSegments);
		const FVector Radial(0.0f, FMath::Cos(Angle), FMath::Sin(Angle));
		const FVector Tangent(0.0f, -FMath::Sin(Angle), FMath::Cos(Angle));
		const FTransform SegmentTransform(
			FRotationMatrix::MakeFromZ(Tangent).Rotator(),
			Radial * SegmentCenterRadius,
			SegmentScale);
		SteeringWheelVisual->AddInstance(SegmentTransform);
	}

	for (int32 Index = 0; Index < 3; ++Index)
	{
		const float Angle = 2.0f * PI * static_cast<float>(Index) / 3.0f;
		const FVector Radial(0.0f, FMath::Cos(Angle), FMath::Sin(Angle));
		const FTransform SpokeTransform(
			FRotationMatrix::MakeFromZ(Radial).Rotator(),
			Radial * (RimRadius * 0.55f),
			FVector(0.025f, 0.025f, (RimRadius * 0.32f) / FMath::Max(CylinderSize.Z, KINDA_SMALL_NUMBER)));
		SteeringWheelVisual->AddInstance(SpokeTransform);
	}

	const FTransform HubTransform(
		FRotationMatrix::MakeFromZ(FVector(1.0f, 0.0f, 0.0f)).Rotator(),
		FVector::ZeroVector,
		FVector(0.05f, 0.05f, 0.04f) * (OutsideDiameterCm / SteeringWheelOutsideDiameterCm));
	SteeringWheelVisual->AddInstance(HubTransform);
}

void ATP_VehicleAdvPawn::ApplyCockpitLayoutToVehicle()
{
	if (!DriverSeat)
	{
		return;
	}
	if (USceneComponent* WheelFrame = GetDriverSteeringWheelComponent())
	{
		WheelFrame->SetRelativeTransform(DriverSeat->CockpitLayout.SteeringWheelTransform);
	}
	if (SteeringWheelVisual)
	{
		RebuildSteeringWheelGeometry();
	}
}

FCountyVehicleCockpitLayout ATP_VehicleAdvPawn::GetVehicleCockpitLayout_Implementation() const
{
	return DriverSeat ? DriverSeat->CockpitLayout : FCountyVehicleCockpitLayout();
}

USceneComponent* ATP_VehicleAdvPawn::GetVehicleCockpitFrame_Implementation() const
{
	return GetMesh();
}

USceneComponent* ATP_VehicleAdvPawn::GetVehicleSteeringWheelFrame_Implementation() const
{
	return GetDriverSteeringWheelComponent();
}

ACharacter* ATP_VehicleAdvPawn::GetVehicleDriver_Implementation() const
{
	return DriverSeat ? DriverSeat->GetOccupant() : nullptr;
}

bool ATP_VehicleAdvPawn::CanAcceptVehicleDriver_Implementation(ACharacter* Character) const
{
	return IsValid(Character) && DriverSeat && !DriverSeat->GetOccupant() && ChaosVehicleMovement
		&& FVector::DistSquared(Character->GetActorLocation(), GetActorLocation())
			<= FMath::Square(CountyGameplayContracts::Vehicle::DriverInteractionRangeCm)
		&& FMath::Abs(ChaosVehicleMovement->GetForwardSpeed()) <= DriverSeat->MaximumSeatTransitionSpeed
		&& DriverSeat->EvaluateOccupantFit(Character).IsCompatible();
}

bool ATP_VehicleAdvPawn::TryEnterVehicle_Implementation(ACharacter* Character)
{
	return CanAcceptVehicleDriver_Implementation(Character) && DriverSeat->TryEnter(Character);
}

bool ATP_VehicleAdvPawn::TryExitVehicle_Implementation(ACharacter* Character)
{
	return DriverSeat && DriverSeat->TryExit(Character);
}

float ATP_VehicleAdvPawn::GetVehicleForwardSpeedCmPerSecond_Implementation() const
{
	return ChaosVehicleMovement ? ChaosVehicleMovement->GetForwardSpeed() : 0.0f;
}

float ATP_VehicleAdvPawn::GetVehicleSeatTransitionSpeedCmPerSecond_Implementation() const
{
	return DriverSeat ? DriverSeat->MaximumSeatTransitionSpeed : 0.0f;
}

void ATP_VehicleAdvPawn::RequestSafeDriverExitStop_Implementation()
{
	if (!ChaosVehicleMovement)
	{
		return;
	}

	if (!bSafeDriverExitStopPending)
	{
		bReverseAsBrakeBeforeSafeExit = ChaosVehicleMovement->bReverseAsBrake;
	}
	bSafeDriverExitStopPending = true;

	// S normally brakes while moving and automatically selects reverse at rest.
	// Egress needs an unambiguous service-brake stop: if the reverse rule remains
	// active, the vehicle can begin backing up before the exit request completes.
	ChaosVehicleMovement->bReverseAsBrake = false;
	ChaosVehicleMovement->SetThrottleInput(0.0f);
	ChaosVehicleMovement->SetSteeringInput(0.0f);
	ChaosVehicleMovement->SetBrakeInput(1.0f);
	ChaosVehicleMovement->SetHandbrakeInput(false);
	ChaosVehicleMovement->SetParked(false);
	ChaosVehicleMovement->SetSleeping(false);
	BrakeLights(true);
}

void ATP_VehicleAdvPawn::SecureVehicleAfterDriverExit_Implementation()
{
	SecureAfterDriverExit();
}

void ATP_VehicleAdvPawn::ToggleVehicleCamera_Implementation()
{
	DoToggleCamera();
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
	if (const USceneComponent* SteeringWheel = GetDriverSteeringWheelComponent())
	{
		VisualSteeringWheelBaseRotation = SteeringWheel->GetRelativeRotation();
	}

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

	if (!GIsAutomationTesting && !IsRunningDedicatedServer() && GetWorld())
	{
		if (USoundWave* EngineWave = LoadObject<USoundWave>(nullptr, TEXT("/Game/County/Audio/SFX/SFX_CarEngine_Loop.SFX_CarEngine_Loop")))
		{
			EngineAudioComp->SetSound(EngineWave);
			EngineAudioComp->SetVolumeMultiplier(0.18f);
			EngineAudioComp->SetPitchMultiplier(0.80f);
			EngineAudioComp->Play();
		}
		if (USoundWave* TireWave = LoadObject<USoundWave>(nullptr, TEXT("/Game/County/Audio/SFX/SFX_TireRoad_Loop.SFX_TireRoad_Loop")))
		{
			TireAudioComp->SetSound(TireWave);
			TireAudioComp->SetVolumeMultiplier(0.0f);
			TireAudioComp->Play();
		}
	}
}

void ATP_VehicleAdvPawn::ApplyAutomaticTransmissionProfile()
{
	if (!ChaosVehicleMovement)
	{
		return;
	}

	FVehicleTransmissionConfig& Transmission = ChaosVehicleMovement->TransmissionSetup;
	Transmission.bUseAutomaticGears = true;
	Transmission.bUseAutoReverse = true;
	Transmission.FinalRatio = FMath::Max(1.0f, AutomaticTransmissionProfile.FinalDriveRatio);
	Transmission.GearChangeTime = FMath::Clamp(AutomaticTransmissionProfile.GearChangeTimeSeconds, 0.05f, 1.0f);
	Transmission.TransmissionEfficiency = 0.90f;
	const int32 GearCount = FMath::Clamp(AutomaticTransmissionProfile.ForwardGearCount, 2, 10);
	Transmission.ForwardGearRatios.SetNum(GearCount);
	Transmission.ReverseGearRatios = {FMath::Max(1.0f, AutomaticTransmissionProfile.ReverseGearRatio)};

	FVehicleEngineConfig& Engine = ChaosVehicleMovement->EngineSetup;
	const float AuthoredMaxRPM = FMath::Max(1000.0f, Engine.MaxRPM);
	float MaxRPM = AuthoredMaxRPM;
	const float IdleRPM = FMath::Clamp(Engine.EngineIdleRPM, 0.0f, MaxRPM - 500.0f);
	float PeakPowerRPM = MaxRPM;
	float PeakPower = 0.0f;
	float LastUsableTorqueRPM = IdleRPM;
	const FRichCurve* TorqueCurve = Engine.TorqueCurve.GetRichCurveConst();
	if (TorqueCurve && !TorqueCurve->IsEmpty() && Engine.MaxTorque > UE_KINDA_SMALL_NUMBER)
	{
		constexpr int32 EngineCurveSamples = 128;
		const float MinimumUsableTorque = Engine.MaxTorque * 0.15f;
		for (int32 SampleIndex = 0; SampleIndex <= EngineCurveSamples; ++SampleIndex)
		{
			const float SampleRPM = FMath::Lerp(IdleRPM, AuthoredMaxRPM,
				static_cast<float>(SampleIndex) / static_cast<float>(EngineCurveSamples));
			const float TorqueNm = Engine.GetTorqueFromRPM(SampleRPM);
			const float EnginePowerProxy = TorqueNm * SampleRPM;
			if (TorqueNm >= MinimumUsableTorque)
			{
				LastUsableTorqueRPM = SampleRPM;
			}
			if (EnginePowerProxy > PeakPower)
			{
				PeakPower = EnginePowerProxy;
				PeakPowerRPM = SampleRPM;
			}
		}

		// Some template cars author a 7000 RPM redline over a curve that has
		// already fallen to zero torque near 5000 RPM. Cap the simulated redline
		// at the curve's measured usable range so the final gear remains drivable.
		if (LastUsableTorqueRPM >= IdleRPM + 500.0f && LastUsableTorqueRPM < AuthoredMaxRPM - 100.0f)
		{
			Engine.MaxRPM = LastUsableTorqueRPM;
			MaxRPM = Engine.MaxRPM;
			PeakPowerRPM = FMath::Min(PeakPowerRPM, MaxRPM);
		}
	}

	const float RPMFromEngineCurve = PeakPowerRPM * AutomaticTransmissionProfile.UpshiftRPMFraction;
	Transmission.ChangeUpRPM = FMath::Clamp(FMath::Min(MaxRPM * 0.75f, RPMFromEngineCurve),
		IdleRPM + 250.0f, MaxRPM - 100.0f);
	Transmission.ChangeDownRPM = FMath::Clamp(MaxRPM * AutomaticTransmissionProfile.DownshiftRPMFraction,
		IdleRPM + 100.0f, Transmission.ChangeUpRPM - 500.0f);

	float WheelRadiusCm = 0.0f;
	const FVector MeshScale = GetMesh() ? GetMesh()->GetComponentScale().GetAbs() : FVector::OneVector;
	const float WheelRadiusScale = FMath::Max3(MeshScale.X, MeshScale.Y, MeshScale.Z);
	for (const FChaosWheelSetup& WheelSetup : ChaosVehicleMovement->WheelSetups)
	{
		if (WheelSetup.WheelClass)
		{
			if (const UChaosVehicleWheel* WheelDefaults = WheelSetup.WheelClass->GetDefaultObject<UChaosVehicleWheel>())
			{
				WheelRadiusCm = FMath::Max(WheelRadiusCm, WheelDefaults->WheelRadius * WheelRadiusScale);
			}
		}
	}

	if (WheelRadiusCm > UE_KINDA_SMALL_NUMBER)
	{
		// Calibrate the last gear so engine redline corresponds to the configured design
		// speed. Earlier gears are spread logarithmically to keep shifts evenly spaced.
		const float SpeedCmPerSecond = FMath::Max(1.0f, AutomaticTransmissionProfile.TargetTopSpeedMPH) * 44.704f;
		const float WheelRPMAtTargetSpeed = SpeedCmPerSecond / (2.0f * PI * WheelRadiusCm) * 60.0f;
		const float TopGearRatio = FMath::Max(0.45f, MaxRPM / (WheelRPMAtTargetSpeed * Transmission.FinalRatio));
		const float FirstGearRatio = FMath::Max(AutomaticTransmissionProfile.FirstGearRatio, TopGearRatio * 1.2f);
		const float RatioStep = FMath::Pow(FirstGearRatio / TopGearRatio, 1.0f / static_cast<float>(GearCount - 1));
		for (int32 GearIndex = 0; GearIndex < GearCount; ++GearIndex)
		{
			Transmission.ForwardGearRatios[GearIndex] = FirstGearRatio / FMath::Pow(RatioStep, static_cast<float>(GearIndex));
		}
	}
	else
	{
		// Keep safe fallback ratios if a derived vehicle omitted its wheel classes.
		Transmission.ForwardGearRatios = {3.9f, 3.0f, 2.3f, 1.8f, 1.4f, 1.1f};
	}

	ChaosVehicleMovement->SetUseAutomaticGears(true);
	UE_LOG(LogTP_VehicleAdv, Display,
		TEXT("VehicleTelemetry: %s automatic %d-speed profile, first %.2f/top %.2f, final %.2f, reverse %.2f, shift up/down %.0f/%.0f RPM, authored/effective redline %.0f/%.0f RPM, peak-power RPM %.0f, target %.1f MPH, wheel radius %.1f cm"),
		*GetNameSafe(this), GearCount, Transmission.ForwardGearRatios[0], Transmission.ForwardGearRatios.Last(),
		Transmission.FinalRatio, Transmission.ReverseGearRatios[0], Transmission.ChangeUpRPM, Transmission.ChangeDownRPM,
		AuthoredMaxRPM, MaxRPM, PeakPowerRPM,
		AutomaticTransmissionProfile.TargetTopSpeedMPH, WheelRadiusCm);
}

void ATP_VehicleAdvPawn::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	// clear the flipped check timer
	GetWorld()->GetTimerManager().ClearTimer(FlipCheckTimer);

	Super::EndPlay(EndPlayReason);
}

void ATP_VehicleAdvPawn::RefreshVehicleDynamicsSetup()
{
	if (!ChaosVehicleMovement)
	{
		return;
	}

	// A data-driven model can replace wheel classes after component registration.
	// Recalculate its ratios from the final wheels and engine before Chaos rebuilds.
	ApplyAutomaticTransmissionProfile();
	ChaosVehicleMovement->RecreatePhysicsState();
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

	// Universal fuel consumption on all base ATP_VehicleAdvPawn cars
	if (GetController() && ChaosVehicleMovement && !ChaosVehicleMovement->IsParked() && FuelTankCapacityLiters > 0.0f)
	{
		const float DistanceThisTickKm = SpeedKmh * (Delta / 3600.0f);
		const float Throttle = ChaosVehicleMovement->GetThrottleInput();
		const float FuelUsed = DistanceThisTickKm * (FuelConsumptionLitersPer100Km / 100.0f)
			+ (0.85f * (Delta / 3600.0f) * (0.15f + Throttle));
		if (FuelUsed > 0.0f)
		{
			CurrentFuelLiters = FMath::Clamp(CurrentFuelLiters - FuelUsed, 0.0f, FuelTankCapacityLiters);
		}
		if (CurrentFuelLiters <= 0.0f && Throttle > 0.0f)
		{
			ChaosVehicleMovement->SetThrottleInput(0.0f);
		}
	}

	if (!GIsAutomationTesting && EngineAudioComp && TireAudioComp && ChaosVehicleMovement)
	{
		const float MaxRPM = FMath::Max(1000.0f, ChaosVehicleMovement->EngineSetup.MaxRPM);
		const float RPMFrac = FMath::Clamp(ChaosVehicleMovement->GetEngineRotationSpeed() / MaxRPM, 0.0f, 1.25f);
		const float Throttle = ChaosVehicleMovement->GetThrottleInput();
		const float SpeedAlpha = FMath::Clamp(SpeedKmh / 110.0f, 0.0f, 1.0f);
		const bool bParked = ChaosVehicleMovement->IsParked();

		const float TargetEngPitch = FMath::Clamp(0.76f + RPMFrac * 1.15f + Throttle * 0.20f, 0.72f, 2.25f);
		const float TargetEngVol = bParked ? 0.12f : FMath::Clamp(0.24f + Throttle * 0.28f + SpeedAlpha * 0.20f, 0.16f, 0.65f);
		EngineAudioComp->SetPitchMultiplier(FMath::FInterpTo(EngineAudioComp->PitchMultiplier, TargetEngPitch, Delta, 8.0f));
		EngineAudioComp->SetVolumeMultiplier(FMath::FInterpTo(EngineAudioComp->VolumeMultiplier, TargetEngVol, Delta, 8.0f));

		const float TargetTireVol = (bMovingOnGround && !bParked && SpeedKmh > 6.0f) ? (SpeedAlpha * 0.44f) : 0.0f;
		TireAudioComp->SetVolumeMultiplier(TargetTireVol);
		TireAudioComp->SetPitchMultiplier(0.84f + SpeedAlpha * 0.52f);
	}
	const int32 CurrentGear = ChaosVehicleMovement->GetCurrentGear();
	if (CurrentGear != LastTelemetryGear)
	{
		UE_LOG(LogTP_VehicleAdv, Display,
			TEXT("VehicleTelemetry: %s gear %d (target %d), speed %.1f MPH, engine %.0f/%.0f RPM"),
			*GetNameSafe(this), CurrentGear, ChaosVehicleMovement->GetTargetGear(),
			FMath::Abs(ChaosVehicleMovement->GetForwardSpeed()) * 0.0223694f,
			ChaosVehicleMovement->GetEngineRotationSpeed(), ChaosVehicleMovement->EngineSetup.MaxRPM);
		LastTelemetryGear = CurrentGear;
	}
	VehicleTelemetryLogAccumulator += Delta;
	if (VehicleTelemetryLogAccumulator >= 1.0f)
	{
		VehicleTelemetryLogAccumulator = FMath::Fmod(VehicleTelemetryLogAccumulator, 1.0f);
		const float SpeedCmPerSecond = ChaosVehicleMovement->GetForwardSpeed();
		if (GetController() || FMath::Abs(SpeedCmPerSecond) > 20.0f ||
			ChaosVehicleMovement->GetThrottleInput() > 0.01f || ChaosVehicleMovement->GetBrakeInput() > 0.01f)
		{
			const float EngineRPM = ChaosVehicleMovement->GetEngineRotationSpeed();
			const float EstimatedEngineTorqueNm = ChaosVehicleMovement->EngineSetup.GetTorqueFromRPM(EngineRPM)
				* ChaosVehicleMovement->GetThrottleInput();
			int32 GroundedWheelCount = 0;
			float AppliedWheelBrakeTorqueNm = 0.0f;
			const int32 WheelCount = ChaosVehicleMovement->GetNumWheels();
			for (int32 WheelIndex = 0; WheelIndex < WheelCount; ++WheelIndex)
			{
				const FWheelStatus& WheelState = ChaosVehicleMovement->GetWheelState(WheelIndex);
				GroundedWheelCount += WheelState.bInContact ? 1 : 0;
				AppliedWheelBrakeTorqueNm += WheelState.BrakeTorque;
			}
			UE_LOG(LogTP_VehicleAdv, Display,
				TEXT("VehicleTelemetry: %s state speed %.1f MPH, gear %d/%d, direction %s, engine %.0f/%.0f RPM, torque %.0f Nm, throttle %.2f, brake %.2f, steer %.2f, parked %s, grounded %d/%d, wheel-brake %.0f Nm"),
				*GetNameSafe(this), SpeedCmPerSecond * 0.0223694f,
				CurrentGear, ChaosVehicleMovement->GetTargetGear(),
				SpeedCmPerSecond < -20.0f ? TEXT("reverse") : (SpeedCmPerSecond > 20.0f ? TEXT("forward") : TEXT("stationary")),
				ChaosVehicleMovement->GetEngineRotationSpeed(), ChaosVehicleMovement->EngineSetup.MaxRPM,
				EstimatedEngineTorqueNm, ChaosVehicleMovement->GetThrottleInput(),
				ChaosVehicleMovement->GetBrakeInput(), ChaosVehicleMovement->GetSteeringInput(),
				ChaosVehicleMovement->IsParked() ? TEXT("yes") : TEXT("no"),
				GroundedWheelCount, WheelCount, AppliedWheelBrakeTorqueNm);
		}
	}
	// Positive Chaos steering turns the vehicle right. The wheel and its imported
	// pivot can have different local axes across vehicle models, so normalize the
	// input sign against the pivot's actual axis in vehicle space. A right turn
	// must always rotate the wheel clockwise from the driver's seat, and the hand
	// IK follows that same frame.
	const FVector WheelAxisInVehicle = VisualSteeringWheelBaseRotation.Quaternion()
		.RotateVector(GetDriverSteeringWheelRotationAxisLocal()).GetSafeNormal();
	const float WheelAxisForwardAlignment = FVector::DotProduct(WheelAxisInVehicle, FVector::ForwardVector);
	const float RightTurnRotationSign = WheelAxisForwardAlignment < 0.0f ? 1.0f : -1.0f;
	// Keep the procedural hand targets on their respective sides of the wheel.
	// A larger angle makes both arms cross because there is not yet a hand-over-hand
	// regrip animation. This is visual-only; Chaos still receives the full steering input.
	const float TargetSteeringWheelAngle = ChaosVehicleMovement->GetSteeringInput()
		* MaxVisualSteeringWheelAngleDegrees * RightTurnRotationSign;
	// Bound angular velocity so wheel and hand IK ease into the target rather than
	// snapping when keyboard steering changes from neutral to full input.
	VisualSteeringWheelAngleDegrees = FMath::FInterpConstantTo(
		VisualSteeringWheelAngleDegrees, TargetSteeringWheelAngle, Delta, VisualSteeringWheelTurnRateDegreesPerSecond);
	if (USceneComponent* SteeringWheel = GetDriverSteeringWheelComponent())
	{
		const FVector RotationAxis = GetDriverSteeringWheelRotationAxisLocal().GetSafeNormal();
		const FQuat SteeringOffset(RotationAxis, FMath::DegreesToRadians(VisualSteeringWheelAngleDegrees));
		SteeringWheel->SetRelativeRotation((VisualSteeringWheelBaseRotation.Quaternion() * SteeringOffset).Rotator());
	}
}

void ATP_VehicleAdvPawn::UpdateSpeedPresentation(const float SpeedKmh)
{
	const float SpeedAlpha = FMath::Clamp(SpeedKmh / 100.0f, 0.0f, 1.0f);
	BackCamera->SetFieldOfView(FMath::Lerp(92.0f, 110.0f, SpeedAlpha));
	FrontCamera->SetFieldOfView(FMath::Lerp(90.0f, 99.0f, SpeedAlpha));
	BackSpringArm->CameraLagSpeed = FMath::Lerp(10.0f, 5.0f, SpeedAlpha);
	BackSpringArm->CameraRotationLagSpeed = FMath::Lerp(5.0f, 2.5f, SpeedAlpha);
}

void ATP_VehicleAdvPawn::UpdateChaseCameraAlignment(const float ForwardSpeedCmPerSecond, const float /*DeltaSeconds*/)
{
	const bool bIsMovingForward = ForwardSpeedCmPerSecond > 30.0f;
	if (!bIsMovingForward)
	{
		bWasMovingForward = false;
		return;
	}

	if (bWasMovingForward)
	{
		return;
	}

	// Recenter only on the stopped/reverse-to-forward transition. Leaving the boom alone
	// afterward lets the driver's mouse orbit remain under their control while moving.
	bWasMovingForward = true;
	const FRotator CameraRotation = BackSpringArm->GetRelativeRotation();
	BackSpringArm->SetRelativeRotation(FRotator(CameraRotation.Pitch, 0.0f, CameraRotation.Roll));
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
	if (bSafeDriverExitStopPending)
	{
		ChaosVehicleMovement->SetSteeringInput(0.0f);
		return;
	}
	// add the input
	ChaosVehicleMovement->SetSteeringInput(SteeringValue);
}

void ATP_VehicleAdvPawn::DoThrottle(float ThrottleValue)
{
	if (bSafeDriverExitStopPending)
	{
		ChaosVehicleMovement->SetThrottleInput(0.0f);
		ChaosVehicleMovement->SetBrakeInput(1.0f);
		return;
	}
	if (!HasFuel())
	{
		ChaosVehicleMovement->SetThrottleInput(0.0f);
		return;
	}
	const float DriveInput = FMath::Clamp(ThrottleValue, 0.0f, 1.0f);
	if (DriveInput > KINDA_SMALL_NUMBER)
	{
		ChaosVehicleMovement->SetSleeping(false);
		ChaosVehicleMovement->SetParked(false);
		ChaosVehicleMovement->SetHandbrakeInput(false);
	}
	ChaosVehicleMovement->SetBrakeInput(0.0f);
	ChaosVehicleMovement->SetThrottleInput(DriveInput);
}

void ATP_VehicleAdvPawn::DoBrake(float BrakeValue)
{
	if (bSafeDriverExitStopPending)
	{
		ChaosVehicleMovement->SetThrottleInput(0.0f);
		ChaosVehicleMovement->SetBrakeInput(1.0f);
		return;
	}
	const float ReverseInput = FMath::Clamp(BrakeValue, 0.0f, 1.0f);
	if (ReverseInput <= KINDA_SMALL_NUMBER)
	{
		ChaosVehicleMovement->SetThrottleInput(0.0f);
		ChaosVehicleMovement->SetBrakeInput(0.0f);
		return;
	}
	if (ReverseInput > KINDA_SMALL_NUMBER)
	{
		ChaosVehicleMovement->SetSleeping(false);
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

void ATP_VehicleAdvPawn::SecureAfterDriverExit()
{
	// Egress is only allowed below the low speed threshold. Remove any residual
	// momentum and hold the service brake while unoccupied so a slope or a weak
	// rear handbrake cannot send the vehicle rolling away.
	ChaosVehicleMovement->SetThrottleInput(0.0f);
	ChaosVehicleMovement->SetBrakeInput(1.0f);
	ChaosVehicleMovement->SetSteeringInput(0.0f);
	ChaosVehicleMovement->SetHandbrakeInput(true);
	ChaosVehicleMovement->bReverseAsBrake = bReverseAsBrakeBeforeSafeExit;
	bSafeDriverExitStopPending = false;
	ChaosVehicleMovement->SetParked(true);
	if (GetMesh() && GetMesh()->IsSimulatingPhysics())
	{
		GetMesh()->SetPhysicsLinearVelocity(FVector::ZeroVector);
		GetMesh()->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	}
	ChaosVehicleMovement->SetSleeping(true);
	BrakeLights(true);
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
	// Keep mouse orbit available in both cockpit and chase camera modes.
	USpringArmComponent* ActiveSpringArm = bFrontCameraActive ? FrontSpringArm : BackSpringArm;
	if (ActiveSpringArm)
	{
		FRotator CameraRotation = ActiveSpringArm->GetRelativeRotation();
		CameraRotation.Yaw = FRotator::NormalizeAxis(CameraRotation.Yaw + YawDelta);
		ActiveSpringArm->SetRelativeRotation(CameraRotation);
	}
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

void ATP_VehicleAdvPawn::ConsumeFuelLiters(const float AmountLiters)
{
	if (AmountLiters > 0.0f)
	{
		CurrentFuelLiters = FMath::Clamp(CurrentFuelLiters - AmountLiters, 0.0f, FMath::Max(1.0f, FuelTankCapacityLiters));
	}
}

float ATP_VehicleAdvPawn::RefuelVehicleLiters_Implementation(float AmountLiters)
{
	if (AmountLiters <= 0.0f || FuelTankCapacityLiters <= 0.0f)
	{
		return 0.0f;
	}
	const float Space = FMath::Max(0.0f, FuelTankCapacityLiters - CurrentFuelLiters);
	const float Added = FMath::Min(Space, AmountLiters);
	CurrentFuelLiters = FMath::Clamp(CurrentFuelLiters + Added, 0.0f, FuelTankCapacityLiters);
	return Added;
}

float ATP_VehicleAdvPawn::GetVehicleFuelFraction_Implementation() const
{
	return FuelTankCapacityLiters > 0.0f
		? FMath::Clamp(CurrentFuelLiters / FuelTankCapacityLiters, 0.0f, 1.0f)
		: 0.0f;
}

float ATP_VehicleAdvPawn::GetVehicleFuelLiters_Implementation() const
{
	return FMath::Max(0.0f, CurrentFuelLiters);
}

float ATP_VehicleAdvPawn::GetVehicleFuelCapacityLiters_Implementation() const
{
	return FMath::Max(1.0f, FuelTankCapacityLiters);
}

bool ATP_VehicleAdvPawn::RepairVehicleCondition_Implementation(float AmountBps, const FString& ServiceDescription)
{
	return false;
}

#undef LOCTEXT_NAMESPACE
