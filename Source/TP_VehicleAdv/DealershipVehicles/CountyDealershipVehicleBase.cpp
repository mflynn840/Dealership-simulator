// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyDealershipVehicleBase.h"

#include "Animation/AnimInstance.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/AudioComponent.h"
#include "ChaosVehicleWheel.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Curves/CurveFloat.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"
#include "TP_VehicleAdv/TP_VehicleAdv.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "CountyDealershipVehicle"

ACountyDealershipVehicleBase::ACountyDealershipVehicleBase()
{
	PrimaryActorTick.bCanEverTick = true;

	// Load a base physics skeleton - we'll use the offroad car's skeleton as the shared Chaos base
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> PhysicsChassis(TEXT("/Game/Vehicles/OffroadCar/SKM_Offroad.SKM_Offroad"));
	if (PhysicsChassis.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(PhysicsChassis.Object);
		// Keep the shared Chaos skeleton for suspension and collision, while rendering the dealership vehicle body below
		GetMesh()->SetVisibility(false, false);
		GetMesh()->SetHiddenInGame(true, false);
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> VehicleAnimation(TEXT("/Game/Vehicles/OffroadCar/Offroad_AnimBP"));
	if (VehicleAnimation.Succeeded())
	{
		GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		GetMesh()->SetAnimInstanceClass(VehicleAnimation.Class);
	}

	// Cabin fill light for interior visibility
	DriverCabinFillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("DriverCabinFillLight"));
	DriverCabinFillLight->SetupAttachment(GetRootComponent());
	DriverCabinFillLight->SetIntensity(7000.0f);
	DriverCabinFillLight->SetAttenuationRadius(500.0f);
	DriverCabinFillLight->SetCastShadows(false);

	RuntimeState.VehicleInstanceId = FGuid::NewGuid();
	RuntimeState.FuelLevel = 1.0f;
	RuntimeState.ConditionBps = 10000;
	RuntimeState.OdometerKm = 0;
	RuntimeState.bIsParked = true;
	RuntimeState.bEngineRunning = false;
}

void ACountyDealershipVehicleBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyVehicleSpec();
}

void ACountyDealershipVehicleBase::BeginPlay()
{
	Super::BeginPlay();

	if (!GIsAutomationTesting && !IsRunningDedicatedServer() && GetWorld())
	{
		if (USoundWave* EngineWave = LoadObject<USoundWave>(nullptr, TEXT("/Game/County/Audio/SFX/SFX_CarEngine_Loop.SFX_CarEngine_Loop")))
		{
			GetEngineAudioComponent()->SetSound(EngineWave);
			GetEngineAudioComponent()->SetVolumeMultiplier(0.18f);
			GetEngineAudioComponent()->SetPitchMultiplier(0.80f);
			GetEngineAudioComponent()->Play();
		}
		if (USoundWave* TireWave = LoadObject<USoundWave>(nullptr, TEXT("/Game/County/Audio/SFX/SFX_TireRoad_Loop.SFX_TireRoad_Loop")))
		{
			GetTireAudioComponent()->SetSound(TireWave);
			GetTireAudioComponent()->SetVolumeMultiplier(0.0f);
			GetTireAudioComponent()->Play();
		}
	}

	// Initialize from runtime state if loaded
	if (RuntimeState.VehicleInstanceId.IsValid())
	{
		ApplyPaintToVisuals();
		SetupPhysicsFromSpec();
	}
}

void ACountyDealershipVehicleBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!RuntimeState.bIsParked && RuntimeState.bEngineRunning && GetChaosVehicleMovement())
	{
		const float SpeedKmh = FMath::Abs(GetChaosVehicleMovement()->GetForwardSpeed()) * 0.036f;
		const float Throttle = GetChaosVehicleMovement()->GetThrottleInput();
		const bool bIsCityDriving = SpeedKmh < 60.0f;

		// Estimate fuel consumption per tick
		const float ConsumptionPerKm = bIsCityDriving
			? VehicleSpec.Fuel.CityConsumption / 100.0f
			: VehicleSpec.Fuel.CombinedConsumption / 100.0f;

		const float DistanceThisTickKm = SpeedKmh * (DeltaSeconds / 3600.0f);
		const float FuelUsed = DistanceThisTickKm * ConsumptionPerKm + VehicleSpec.Fuel.IdleConsumptionPerHour * (DeltaSeconds / 3600.0f) * Throttle;

		RuntimeState.FuelLevel = FMath::Clamp(RuntimeState.FuelLevel - FuelUsed / VehicleSpec.Fuel.TankCapacity, 0.0f, 1.0f);
		RuntimeState.OdometerKm += DistanceThisTickKm;

		// Apply driving wear
		ApplyDrivingWear(DistanceThisTickKm);

		// Auto-stop engine if fuel depleted
		if (RuntimeState.FuelLevel <= 0.0f)
		{
			RuntimeState.bEngineRunning = false;
			GetChaosVehicleMovement()->SetThrottleInput(0.0f);
			GetChaosVehicleMovement()->SetBrakeInput(1.0f);
		}
	}

	UpdateWheelVisuals(DeltaSeconds);
	UpdateSteeringWheelVisual(DeltaSeconds);
	ApplyConditionEffects();

	FuelTankCapacityLiters = FMath::Max(1.0f, VehicleSpec.Fuel.TankCapacity);
	CurrentFuelLiters = FMath::Clamp(RuntimeState.FuelLevel, 0.0f, 1.0f) * FuelTankCapacityLiters;
}

void ACountyDealershipVehicleBase::InitializeFromSpec(const FCountyVehicleSpecData& InSpec)
{
	VehicleSpec = InSpec;
	RuntimeState.VehicleSpecId = InSpec.VehicleId;
	RuntimeState.CurrentPaintColor = InSpec.Economy.BasePriceCents > 0 ? FLinearColor(0.7f, 0.7f, 0.7f, 1.0f) : FLinearColor::White;
	ApplyVehicleSpec();
}

void ACountyDealershipVehicleBase::ApplyVehicleSpec()
{
	BuildVisuals();
	BuildInteriorVisuals();
	SetupWheels();
	SetupPhysicsFromSpec();
	SetupEngineAndTransmissionFromSpec();
	SetupSuspensionFromSpec();
	SetupTiresFromSpec();
	SetupSteeringWheel();
	SetupCamerasFromSpec();
	ApplyPaintToVisuals();

	// Apply cockpit layout to seat component
	if (UVehicleSeatComponent* Seat = GetDriverSeat())
	{
		Seat->CockpitLayout.DriverSeatTransform = VehicleSpec.DriverSeatTransform;
		Seat->CockpitLayout.DriverExitTransforms = VehicleSpec.DriverExitTransforms;
		Seat->CockpitLayout.PelvisContact = VehicleSpec.PelvisContact;
		Seat->CockpitLayout.SteeringWheelTransform = VehicleSpec.SteeringWheelTransform;
		Seat->CockpitLayout.SteeringWheelOutsideDiameterCm = VehicleSpec.SteeringWheelOutsideDiameterCm;
		Seat->CockpitLayout.LeftPedalContact = VehicleSpec.LeftPedalContact;
		Seat->CockpitLayout.RightPedalContact = VehicleSpec.RightPedalContact;
		Seat->CockpitLayout.LeftKneePole = VehicleSpec.LeftKneePole;
		Seat->CockpitLayout.RightKneePole = VehicleSpec.RightKneePole;
		Seat->CockpitLayout.LeftElbowPole = VehicleSpec.LeftElbowPole;
		Seat->CockpitLayout.RightElbowPole = VehicleSpec.RightElbowPole;
		Seat->CockpitLayout.LeftHandContact = VehicleSpec.LeftHandContact;
		Seat->CockpitLayout.RightHandContact = VehicleSpec.RightHandContact;
		Seat->CockpitLayout.FootwellMinimum = VehicleSpec.FootwellMinimum;
		Seat->CockpitLayout.FootwellMaximum = VehicleSpec.FootwellMaximum;
		Seat->CockpitLayout.DriverLegsMinimum = VehicleSpec.DriverLegsMinimum;
		Seat->CockpitLayout.DriverLegsMaximum = VehicleSpec.DriverLegsMaximum;
		Seat->CockpitLayout.CabinMinimum = VehicleSpec.CabinMinimum;
		Seat->CockpitLayout.CabinMaximum = VehicleSpec.CabinMaximum;
		Seat->CockpitLayout.MinimumSteeringReachFraction = 0.62f;
		Seat->CockpitLayout.MaximumSteeringReachFraction = 0.94f;
	}

	ApplyCockpitLayoutToVehicle();
}

FCountyVehicleRuntimeState ACountyDealershipVehicleBase::GetRuntimeState() const
{
	return RuntimeState;
}

void ACountyDealershipVehicleBase::SetRuntimeState(const FCountyVehicleRuntimeState& InState)
{
	RuntimeState = InState;
	RuntimeState.VehicleInstanceId = InState.VehicleInstanceId.IsValid() ? InState.VehicleInstanceId : FGuid::NewGuid();

	// Apply loaded state
	if (InState.CurrentPaintColor != FLinearColor::White)
	{
		SetPaintColor(InState.CurrentPaintColor);
	}
}

void ACountyDealershipVehicleBase::SetPaintColor(const FLinearColor& InColor)
{
	RuntimeState.CurrentPaintColor = InColor;
	ApplyPaintToVisuals();
}

void ACountyDealershipVehicleBase::ConsumeFuel(float DistanceKm, bool bIsCityDriving)
{
	const float ConsumptionPerKm = bIsCityDriving
		? VehicleSpec.Fuel.CityConsumption / 100.0f
		: VehicleSpec.Fuel.CombinedConsumption / 100.0f;

	const float FuelUsed = DistanceKm * ConsumptionPerKm;
	RuntimeState.FuelLevel = FMath::Clamp(RuntimeState.FuelLevel - FuelUsed / VehicleSpec.Fuel.TankCapacity, 0.0f, 1.0f);
}

float ACountyDealershipVehicleBase::GetRangeRemainingKm() const
{
	if (RuntimeState.FuelLevel <= 0.0f)
	{
		return 0.0f;
	}

	const float RemainingFuel = RuntimeState.FuelLevel * VehicleSpec.Fuel.TankCapacity;
	const float AvgConsumption = VehicleSpec.Fuel.CombinedConsumption / 100.0f;
	return RemainingFuel / AvgConsumption;
}

float ACountyDealershipVehicleBase::Refuel(float AmountLitersOrKwh)
{
	const float Capacity = VehicleSpec.Fuel.TankCapacity;
	const float CurrentFuel = RuntimeState.FuelLevel * Capacity;
	const float MaxAdd = Capacity - CurrentFuel;
	const float ActualAdd = FMath::Min(AmountLitersOrKwh, MaxAdd);

	RuntimeState.FuelLevel = (CurrentFuel + ActualAdd) / Capacity;
	return ActualAdd;
}

void ACountyDealershipVehicleBase::AddServiceRecord(const FString& ServiceDescription)
{
	FString Record = FString::Printf(TEXT("[%s] %s - Odo: %lld km"),
		*FDateTime::Now().ToString(), *ServiceDescription, RuntimeState.OdometerKm);
	RuntimeState.ServiceHistory.Add(Record);
	RuntimeState.LastServiceOdometerKm = RuntimeState.OdometerKm;

	// Reset relevant wear based on service type
	if (ServiceDescription.Contains(TEXT("Oil")))
	{
		// Oil change resets engine wear component
	}
	if (ServiceDescription.Contains(TEXT("Tire")))
	{
		RuntimeState.FrontTireWear = 0.0f;
		RuntimeState.RearTireWear = 0.0f;
	}
	if (ServiceDescription.Contains(TEXT("Brake")))
	{
		RuntimeState.BrakeWear = 0.0f;
	}
}

void ACountyDealershipVehicleBase::ApplyDrivingWear(float DistanceKm)
{
	// Wear rates per 1000 km
	const float TireWearPer1000Km = 150.0f; // bps
	const float BrakeWearPer1000Km = 100.0f; // bps
	const float ConditionWearPer1000Km = 50.0f; // bps

	const float DistanceFactor = DistanceKm / 1000.0f;

	RuntimeState.FrontTireWear = FMath::Min(10000.0f, RuntimeState.FrontTireWear + TireWearPer1000Km * DistanceFactor);
	RuntimeState.RearTireWear = FMath::Min(10000.0f, RuntimeState.RearTireWear + TireWearPer1000Km * DistanceFactor);
	RuntimeState.BrakeWear = FMath::Min(10000.0f, RuntimeState.BrakeWear + BrakeWearPer1000Km * DistanceFactor);

	// Overall condition degradation
	const float TotalWear = (RuntimeState.FrontTireWear + RuntimeState.RearTireWear + RuntimeState.BrakeWear) / 3.0f;
	RuntimeState.ConditionBps = FMath::Max(0.0f, 10000.0f - TotalWear);
}

void ACountyDealershipVehicleBase::RepairCondition(float AmountBps)
{
	RuntimeState.ConditionBps = FMath::Min(10000.0f, RuntimeState.ConditionBps + AmountBps);
	RuntimeState.FrontTireWear = FMath::Max(0.0f, RuntimeState.FrontTireWear - AmountBps * 0.5f);
	RuntimeState.RearTireWear = FMath::Max(0.0f, RuntimeState.RearTireWear - AmountBps * 0.5f);
	RuntimeState.BrakeWear = FMath::Max(0.0f, RuntimeState.BrakeWear - AmountBps * 0.5f);
}

bool ACountyDealershipVehicleBase::NeedsService() const
{
	return RuntimeState.ConditionBps < 8000.0f
		|| RuntimeState.FrontTireWear > 5000.0f
		|| RuntimeState.RearTireWear > 5000.0f
		|| RuntimeState.BrakeWear > 5000.0f
		|| (RuntimeState.OdometerKm - RuntimeState.LastServiceOdometerKm) > 15000;
}

FCountyVehicleCockpitLayout ACountyDealershipVehicleBase::GetVehicleCockpitLayout_Implementation() const
{
	if (GetDriverSeat())
	{
		return GetDriverSeat()->CockpitLayout;
	}
	return FCountyVehicleCockpitLayout();
}

USceneComponent* ACountyDealershipVehicleBase::GetVehicleCockpitFrame_Implementation() const
{
	return GetMesh();
}

USceneComponent* ACountyDealershipVehicleBase::GetVehicleSteeringWheelFrame_Implementation() const
{
	return IsValid(SteeringWheelPivot) ? SteeringWheelPivot.Get() : GetDriverSteeringWheelComponent();
}

void ACountyDealershipVehicleBase::ApplyCockpitLayoutToVehicle()
{
	Super::ApplyCockpitLayoutToVehicle();

	if (IsValid(SteeringWheelPivot) && GetDriverSeat())
	{
		SteeringWheelPivot->SetRelativeTransform(GetDriverSeat()->CockpitLayout.SteeringWheelTransform);
	}

	if (IsValid(SteeringWheelMesh) && GetDriverSeat())
	{
		UStaticMesh* WheelMesh = SteeringWheelMesh->GetStaticMesh();
		const float SourceDiameter = WheelMesh ? WheelMesh->GetBoundingBox().GetSize().GetMax() : 0.0f;
		if (SourceDiameter > KINDA_SMALL_NUMBER)
		{
			const float WheelScale = GetDriverSeat()->CockpitLayout.SteeringWheelOutsideDiameterCm / SourceDiameter;
			SteeringWheelMesh->SetRelativeScale3D(FVector(WheelScale));
			SteeringWheelMesh->SetRelativeLocation(-WheelMesh->GetBoundingBox().GetCenter() * WheelScale);
		}
	}
}

void ACountyDealershipVehicleBase::BuildVisuals()
{
	// Clear existing visual parts
	for (UStaticMeshComponent* Part : BodyVisualParts)
	{
		if (IsValid(Part))
		{
			Part->DestroyComponent();
		}
	}
	BodyVisualParts.Empty();

	const FRotator ImportAxisConversion(0.0f, -90.0f, 0.0f);

	if (VehicleSpec.BodyMesh)
	{
		UStaticMeshComponent* Body = AddBodyMeshPart(TEXT("VehicleBody"), VehicleSpec.BodyMesh,
			VehicleSpec.PaintMaterial, FTransform(ImportAxisConversion, FVector::ZeroVector));
		if (Body)
		{
			Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Body->SetCollisionObjectType(ECC_Vehicle);
			Body->SetCollisionResponseToAllChannels(ECR_Block);
			Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		}
	}
}

void ACountyDealershipVehicleBase::BuildInteriorVisuals()
{
	for (UStaticMeshComponent* Part : InteriorVisualParts)
	{
		if (IsValid(Part))
		{
			Part->DestroyComponent();
		}
	}
	InteriorVisualParts.Empty();

	const FRotator ImportAxisConversion(0.0f, -90.0f, 0.0f);

	if (VehicleSpec.InteriorMesh)
	{
		UStaticMeshComponent* Interior = AddBodyMeshPart(TEXT("VehicleInterior"), VehicleSpec.InteriorMesh,
			VehicleSpec.TrimMaterial, FTransform(ImportAxisConversion, FVector::ZeroVector));
		if (Interior)
		{
			Interior->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}

	// Steering wheel pivot and mesh
	if (VehicleSpec.SteeringWheelMesh)
	{
		SteeringWheelPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SteeringWheelPivot"));
		SteeringWheelPivot->SetupAttachment(GetMesh());
		SteeringWheelPivot->SetRelativeTransform(VehicleSpec.SteeringWheelTransform);

		SteeringWheelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SteeringWheelMesh"));
		SteeringWheelMesh->SetupAttachment(SteeringWheelPivot);
		SteeringWheelMesh->SetStaticMesh(VehicleSpec.SteeringWheelMesh);
		const FVector SourceWheelSize = VehicleSpec.SteeringWheelMesh->GetBoundingBox().GetSize();
		const float SourceWheelOutsideDiameter = SourceWheelSize.GetMax();
		const float ProfileDiameterCm = VehicleSpec.SteeringWheelOutsideDiameterCm;
		const float WheelScale = SourceWheelOutsideDiameter > KINDA_SMALL_NUMBER
			? ProfileDiameterCm / SourceWheelOutsideDiameter
			: 1.0f;
		SteeringWheelMesh->SetRelativeScale3D(FVector(WheelScale));
		SteeringWheelMesh->SetRelativeLocation(-VehicleSpec.SteeringWheelMesh->GetBoundingBox().GetCenter() * WheelScale);
		SteeringWheelMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SteeringWheelMesh->SetCastShadow(true);
		if (VehicleSpec.TrimMaterial)
		{
			SteeringWheelMesh->SetMaterial(0, VehicleSpec.TrimMaterial);
		}
	}

	// Driver seat
	if (VehicleSpec.InteriorMesh)
	{
		DriverSeatMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DriverSeatMesh"));
		DriverSeatMesh->SetupAttachment(GetRootComponent());
		DriverSeatMesh->SetStaticMesh(VehicleSpec.InteriorMesh);
		DriverSeatMesh->SetRelativeTransform(FTransform(ImportAxisConversion, FVector::ZeroVector));
		DriverSeatMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		DriverSeatMesh->SetCastShadow(true);
		if (VehicleSpec.TrimMaterial)
		{
			DriverSeatMesh->SetMaterial(0, VehicleSpec.TrimMaterial);
		}
	}
}

void ACountyDealershipVehicleBase::SetupWheels()
{
	for (UStaticMeshComponent* Wheel : WheelVisuals)
	{
		if (IsValid(Wheel))
		{
			Wheel->DestroyComponent();
		}
	}
	WheelVisuals.Empty();

	if (!VehicleSpec.FrontWheelMesh || !VehicleSpec.RearWheelMesh)
	{
		return;
	}

	const FRotator ImportAxisConversion(0.0f, -90.0f, 0.0f);

	// Front Left
	UStaticMeshComponent* WheelFL = AddWheelVisual(TEXT("WheelVisual_FL"), TEXT("VisWheel_FL"),
		VehicleSpec.FrontWheelMesh, VehicleSpec.TireMaterial);
	if (WheelFL)
	{
		WheelFL->SetRelativeRotation(ImportAxisConversion);
		const FVector Center = VehicleSpec.FrontWheelMesh->GetBoundingBox().GetCenter();
		WheelFL->SetRelativeLocation(-ImportAxisConversion.RotateVector(Center));
	}

	// Front Right
	UStaticMeshComponent* WheelFR = AddWheelVisual(TEXT("WheelVisual_FR"), TEXT("VisWheel_FR"),
		VehicleSpec.FrontWheelMesh, VehicleSpec.TireMaterial);
	if (WheelFR)
	{
		WheelFR->SetRelativeRotation(ImportAxisConversion);
		const FVector Center = VehicleSpec.FrontWheelMesh->GetBoundingBox().GetCenter();
		WheelFR->SetRelativeLocation(-ImportAxisConversion.RotateVector(Center));
	}

	// Rear Left
	UStaticMeshComponent* WheelRL = AddWheelVisual(TEXT("WheelVisual_RL"), TEXT("VisWheel_BL"),
		VehicleSpec.RearWheelMesh, VehicleSpec.TireMaterial);
	if (WheelRL)
	{
		WheelRL->SetRelativeRotation(ImportAxisConversion);
		const FVector Center = VehicleSpec.RearWheelMesh->GetBoundingBox().GetCenter();
		WheelRL->SetRelativeLocation(-ImportAxisConversion.RotateVector(Center));
	}

	// Rear Right
	UStaticMeshComponent* WheelRR = AddWheelVisual(TEXT("WheelVisual_RR"), TEXT("VisWheel_BR"),
		VehicleSpec.RearWheelMesh, VehicleSpec.TireMaterial);
	if (WheelRR)
	{
		WheelRR->SetRelativeRotation(ImportAxisConversion);
		const FVector Center = VehicleSpec.RearWheelMesh->GetBoundingBox().GetCenter();
		WheelRR->SetRelativeLocation(-ImportAxisConversion.RotateVector(Center));
	}
}

void ACountyDealershipVehicleBase::SetupPhysicsFromSpec()
{
	if (!GetChaosVehicleMovement())
	{
		return;
	}

	// Mass
	GetMesh()->SetMassOverrideInKg(NAME_None, VehicleSpec.Chassis.CurbWeightKg, true);

	// Center of mass
	const float WeightDistFront = VehicleSpec.Chassis.FrontWeightDistributionPercent / 100.0f;
	const float Wheelbase = VehicleSpec.Dimensions.WheelbaseCm;
	const float COM_X = (WeightDistFront - 0.5f) * Wheelbase;
	GetChaosVehicleMovement()->CenterOfMassOverride = FVector(COM_X, 0.0f, VehicleSpec.Chassis.FrontRideHeightCm + VehicleSpec.Chassis.RearRideHeightCm * 0.5f);
	GetChaosVehicleMovement()->bEnableCenterOfMassOverride = true;

	// Chassis height
	GetChaosVehicleMovement()->ChassisHeight = (VehicleSpec.Chassis.FrontRideHeightCm + VehicleSpec.Chassis.RearRideHeightCm) * 0.5f;

	// Steering
	for (int32 WheelIndex = 0; WheelIndex < GetChaosVehicleMovement()->WheelSetups.Num(); ++WheelIndex)
	{
		const auto WheelClass = GetChaosVehicleMovement()->WheelSetups[WheelIndex].WheelClass;
		const auto* Defaults = WheelClass ? WheelClass->GetDefaultObject<UChaosVehicleWheel>() : nullptr;
		if (Defaults && Defaults->bAffectedBySteering && GetChaosVehicleMovement()->Wheels.IsValidIndex(WheelIndex))
		{
			GetChaosVehicleMovement()->SetWheelMaxSteerAngle(WheelIndex, VehicleSpec.Chassis.MaxSteeringAngleDeg);
		}
	}
}

void ACountyDealershipVehicleBase::SetupEngineAndTransmissionFromSpec()
{
	if (!GetChaosVehicleMovement())
	{
		return;
	}

	FVehicleEngineConfig& Engine = GetChaosVehicleMovement()->EngineSetup;
	Engine.MaxTorque = VehicleSpec.Powertrain.PeakTorqueNm;
	Engine.MaxRPM = VehicleSpec.Powertrain.RedlineRPM;

	if (VehicleSpec.TorqueCurve)
	{
		Engine.TorqueCurve.ExternalCurve = VehicleSpec.TorqueCurve;
	}

	FVehicleTransmissionConfig& Transmission = GetChaosVehicleMovement()->TransmissionSetup;
	Transmission.bUseAutomaticGears = true;
	Transmission.bUseAutoReverse = true;
	Transmission.FinalRatio = VehicleSpec.Powertrain.FinalDriveRatio;
	Transmission.GearChangeTime = VehicleSpec.Powertrain.GearChangeTimeSeconds;
	Transmission.TransmissionEfficiency = 0.90f;

	const int32 GearCount = VehicleSpec.Powertrain.ForwardGearCount;
	Transmission.ForwardGearRatios.SetNum(GearCount);
	Transmission.ReverseGearRatios = { VehicleSpec.Powertrain.FirstGearRatio * 2.5f }; // Approximate reverse ratio

	// Calculate gear ratios logarithmically from first to target top speed
	if (VehicleSpec.Dimensions.WheelbaseCm > 0 && VehicleSpec.Tires.RearTireRadiusCm > 0)
	{
		const float WheelRadiusCm = VehicleSpec.Tires.RearTireRadiusCm;
		const float TargetSpeedCmPerSec = VehicleSpec.Performance.TopSpeedKmh * 27.7778f; // km/h to cm/s
		const float WheelRPMAtTargetSpeed = TargetSpeedCmPerSec / (2.0f * PI * WheelRadiusCm) * 60.0f;
		const float TopGearRatio = FMath::Max(0.45f, VehicleSpec.Powertrain.RedlineRPM / (WheelRPMAtTargetSpeed * Transmission.FinalRatio));
		const float FirstGearRatio = FMath::Max(VehicleSpec.Powertrain.FirstGearRatio, TopGearRatio * 1.2f);
		const float RatioStep = FMath::Pow(FirstGearRatio / TopGearRatio, 1.0f / static_cast<float>(GearCount - 1));

		for (int32 GearIndex = 0; GearIndex < GearCount; ++GearIndex)
		{
			Transmission.ForwardGearRatios[GearIndex] = FirstGearRatio / FMath::Pow(RatioStep, static_cast<float>(GearIndex));
		}
	}
	else
	{
		// Safe fallback
		Transmission.ForwardGearRatios = { 3.9f, 3.0f, 2.3f, 1.8f, 1.4f, 1.1f };
	}

	// Shift points from torque curve
	const float IdleRPM = 800.0f;
	const float PeakPowerRPM = VehicleSpec.Powertrain.PeakPowerRPM;
	const float RPMFromEngineCurve = PeakPowerRPM * VehicleSpec.Powertrain.UpshiftRPMFraction;
	Transmission.ChangeUpRPM = FMath::Clamp(FMath::Min(Engine.MaxRPM * 0.75f, RPMFromEngineCurve),
		IdleRPM + 250.0f, Engine.MaxRPM - 100.0f);
	Transmission.ChangeDownRPM = FMath::Clamp(Engine.MaxRPM * VehicleSpec.Powertrain.DownshiftRPMFraction,
		IdleRPM + 100.0f, Transmission.ChangeUpRPM - 500.0f);

	GetChaosVehicleMovement()->SetUseAutomaticGears(true);
}

void ACountyDealershipVehicleBase::SetupSuspensionFromSpec()
{
	if (!GetChaosVehicleMovement())
	{
		return;
	}

	// Note: Chaos suspension setup is per-wheel in the wheel blueprints.
	// These values would be applied to the wheel blueprint defaults.
	// For now, we log the intended values for reference.
	UE_LOG(LogTP_VehicleAdv, Display,
		TEXT("%s suspension: FrontSpring=%.0f N/m, RearSpring=%.0f N/m, FrontDamper=%.0f, RearDamper=%.0f, RideHeight=%.1f/%.1f cm"),
		*GetNameSafe(this),
		VehicleSpec.Chassis.FrontSpringRate, VehicleSpec.Chassis.RearSpringRate,
		VehicleSpec.Chassis.FrontDamperRate, VehicleSpec.Chassis.RearDamperRate,
		VehicleSpec.Chassis.FrontRideHeightCm, VehicleSpec.Chassis.RearRideHeightCm);
}

void ACountyDealershipVehicleBase::SetupTiresFromSpec()
{
	if (!GetChaosVehicleMovement())
	{
		return;
	}

	// Tire config is handled by the wheel blueprint classes (TP_VehicleAdvWheelFront/Rear)
	// These values are for reference and would be set on the wheel blueprint defaults.
	UE_LOG(LogTP_VehicleAdv, Display,
		TEXT("%s tires: Front=%0.1fx%0.1f cm (fric=%.2f), Rear=%0.1fx%0.1f cm (fric=%.2f)"),
		*GetNameSafe(this),
		VehicleSpec.Tires.FrontTireRadiusCm, VehicleSpec.Tires.FrontTireWidthCm, VehicleSpec.Tires.FrontTireFrictionMultiplier,
		VehicleSpec.Tires.RearTireRadiusCm, VehicleSpec.Tires.RearTireWidthCm, VehicleSpec.Tires.RearTireFrictionMultiplier);
}

void ACountyDealershipVehicleBase::SetupSteeringWheel()
{
	// Hide the base procedural steering wheel
	if (GetSteeringWheelVisual())
	{
		GetSteeringWheelVisual()->SetVisibility(false, true);
		GetSteeringWheelVisual()->SetHiddenInGame(true, true);
	}
}

void ACountyDealershipVehicleBase::SetupCamerasFromSpec()
{
	if (GetFrontSpringArm())
	{
		GetFrontSpringArm()->SetRelativeLocation(VehicleSpec.CockpitCameraLocation);
		GetFrontSpringArm()->SetRelativeRotation(VehicleSpec.CockpitCameraRotation);
	}

	if (GetBackSpringArm())
	{
		GetBackSpringArm()->SetRelativeLocation(VehicleSpec.ChaseCameraLocation);
		GetBackSpringArm()->SetRelativeRotation(VehicleSpec.ChaseCameraRotation);
		GetBackSpringArm()->TargetArmLength = VehicleSpec.ChaseCameraArmLength;
		GetBackSpringArm()->SocketOffset.Z = VehicleSpec.ChaseCameraSocketOffsetZ;
	}
}

void ACountyDealershipVehicleBase::ApplyPaintToVisuals()
{
	if (VehicleSpec.PaintMaterial)
	{
		for (UStaticMeshComponent* Part : BodyVisualParts)
		{
			if (IsValid(Part))
			{
				if (UMaterialInstanceDynamic* DynMat = Part->CreateAndSetMaterialInstanceDynamic(0))
				{
					DynMat->SetVectorParameterValue(TEXT("BaseColor"), RuntimeState.CurrentPaintColor);
					DynMat->SetVectorParameterValue(TEXT("PaintColor"), RuntimeState.CurrentPaintColor);
				}
				else if (VehicleSpec.PaintMaterial)
				{
					Part->SetMaterial(0, VehicleSpec.PaintMaterial);
				}
			}
		}
	}
}

UStaticMeshComponent* ACountyDealershipVehicleBase::AddBodyMeshPart(FName ComponentName, UStaticMesh* StaticMesh, UMaterialInterface* Material, const FTransform& RelativeTransform)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
	Part->SetupAttachment(GetRootComponent());
	Part->SetRelativeTransform(RelativeTransform);
	Part->SetStaticMesh(StaticMesh);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetCastShadow(true);
	Part->SetCanEverAffectNavigation(false);
	if (Material)
	{
		Part->SetMaterial(0, Material);
	}
	BodyVisualParts.Add(Part);
	return Part;
}

UStaticMeshComponent* ACountyDealershipVehicleBase::AddWheelVisual(FName ComponentName, FName WheelBone, UStaticMesh* WheelMesh, UMaterialInterface* TireMaterial)
{
	if (!WheelMesh)
	{
		return nullptr;
	}

	UStaticMeshComponent* Wheel = CreateDefaultSubobject<UStaticMeshComponent>(ComponentName);
	Wheel->SetupAttachment(GetMesh(), WheelBone);
	Wheel->SetStaticMesh(WheelMesh);
	Wheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Wheel->SetCastShadow(true);
	if (TireMaterial)
	{
		Wheel->SetMaterial(0, TireMaterial);
	}
	WheelVisuals.Add(Wheel);
	return Wheel;
}

void ACountyDealershipVehicleBase::UpdateWheelVisuals(float DeltaTime)
{
	// Wheel visuals are attached to the shared Chaos skeleton bones; they animate automatically
	// Just ensure they remain visible when physics mesh is hidden
	for (UStaticMeshComponent* Tire : WheelVisuals)
	{
		if (IsValid(Tire))
		{
			Tire->SetVisibility(true, false);
		}
	}
}

void ACountyDealershipVehicleBase::UpdateSteeringWheelVisual(float DeltaTime)
{
	// Steering wheel visual rotation is handled by the base class Tick
	// which rotates the procedural wheel or the imported mesh based on steering input
	if (IsValid(SteeringWheelPivot) && IsValid(SteeringWheelMesh))
	{
		const float CurrentSteeringInput = GetChaosVehicleMovement() ? GetChaosVehicleMovement()->GetSteeringInput() : 0.0f;
		const float MaxSteeringDeg = VehicleSpec.Chassis.MaxSteeringAngleDeg;
		const float TargetAngle = CurrentSteeringInput * MaxSteeringDeg;

		static float CurrentVisualAngle = 0.0f;
		const float TurnRate = 180.0f; // deg/s
		CurrentVisualAngle = FMath::FInterpConstantTo(CurrentVisualAngle, TargetAngle, DeltaTime, TurnRate);

		const FVector RotationAxis = GetDriverSteeringWheelRotationAxisLocal().GetSafeNormal();
		const FQuat SteeringOffset(RotationAxis, FMath::DegreesToRadians(CurrentVisualAngle));
		FRotator BaseRotation = FRotator::ZeroRotator;

		if (VehicleSpec.SteeringWheelMesh)
		{
			BaseRotation = VehicleSpec.SteeringWheelTransform.Rotator();
		}

		SteeringWheelPivot->SetRelativeRotation((BaseRotation.Quaternion() * SteeringOffset).Rotator());
	}
}

void ACountyDealershipVehicleBase::UpdateFuelConsumption(float DeltaTime)
{
	// Handled in Tick
}

void ACountyDealershipVehicleBase::ApplyConditionEffects()
{
	if (!GetChaosVehicleMovement())
	{
		return;
	}

	// Reduce performance based on condition
	const float ConditionFraction = RuntimeState.ConditionBps / 10000.0f;

	if (ConditionFraction < 0.5f)
	{
		// Significant degradation: reduce max torque and increase fuel consumption
		const float DegradationFactor = FMath::Lerp(1.0f, 0.6f, 1.0f - ConditionFraction * 2.0f);
		GetChaosVehicleMovement()->EngineSetup.MaxTorque = VehicleSpec.Powertrain.PeakTorqueNm * DegradationFactor;
	}
	else if (ConditionFraction < 0.8f)
	{
		// Mild degradation
		const float DegradationFactor = FMath::Lerp(1.0f, 0.9f, (0.8f - ConditionFraction) * 5.0f);
		GetChaosVehicleMovement()->EngineSetup.MaxTorque = VehicleSpec.Powertrain.PeakTorqueNm * DegradationFactor;
	}
	else
	{
		// Good condition - use full specs
		GetChaosVehicleMovement()->EngineSetup.MaxTorque = VehicleSpec.Powertrain.PeakTorqueNm;
	}

	// Tire wear affects friction
	const float AvgTireWear = (RuntimeState.FrontTireWear + RuntimeState.RearTireWear) / 2.0f;
	const float TireConditionFactor = 1.0f - (AvgTireWear / 10000.0f) * 0.3f; // Up to 30% friction loss

	// Note: Actual tire friction modification would require per-wheel setup
	// This is logged for reference
	if (AvgTireWear > 1000.0f)
	{
		UE_LOG(LogTP_VehicleAdv, Verbose,
			TEXT("%s tire condition: %.1f%% (friction factor: %.2f)"),
			*GetNameSafe(this), TireConditionFactor * 100.0f, TireConditionFactor);
	}
}

float ACountyDealershipVehicleBase::RefuelVehicleLiters_Implementation(const float AmountLiters)
{
	const float Added = Refuel(AmountLiters);
	FuelTankCapacityLiters = FMath::Max(1.0f, VehicleSpec.Fuel.TankCapacity);
	CurrentFuelLiters = FMath::Clamp(RuntimeState.FuelLevel, 0.0f, 1.0f) * FuelTankCapacityLiters;
	return Added;
}

float ACountyDealershipVehicleBase::GetVehicleFuelFraction_Implementation() const
{
	return FMath::Clamp(RuntimeState.FuelLevel, 0.0f, 1.0f);
}

float ACountyDealershipVehicleBase::GetVehicleFuelLiters_Implementation() const
{
	return GetFuelRemaining();
}

float ACountyDealershipVehicleBase::GetVehicleFuelCapacityLiters_Implementation() const
{
	return FMath::Max(1.0f, VehicleSpec.Fuel.TankCapacity);
}

bool ACountyDealershipVehicleBase::RepairVehicleCondition_Implementation(const float AmountBps, const FString& ServiceDescription)
{
	RepairCondition(AmountBps);
	AddServiceRecord(ServiceDescription);
	return true;
}

#undef LOCTEXT_NAMESPACE
