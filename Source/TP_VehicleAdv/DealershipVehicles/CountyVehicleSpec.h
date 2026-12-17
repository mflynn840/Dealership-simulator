// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "CountyVehicleSpec.generated.h"

class UStaticMesh;
class UMaterialInterface;
class UCurveFloat;
class USkeletalMesh;
class UAnimSequence;

UENUM(BlueprintType)
enum class ECountyVehicleClass : uint8
{
	CompactEconomy UMETA(DisplayName = "Compact Economy Hatchback"),
	FamilySedan UMETA(DisplayName = "Family Sedan"),
	LuxurySedan UMETA(DisplayName = "Luxury Sedan"),
	SportsCoupe UMETA(DisplayName = "Sports Coupe"),
	HighPerformanceSports UMETA(DisplayName = "High-Performance Sports Car"),
	PickupTruck UMETA(DisplayName = "Pickup Truck"),
	CargoVan UMETA(DisplayName = "Cargo Van"),
	FamilySUV UMETA(DisplayName = "Family SUV"),
	LuxurySUV UMETA(DisplayName = "Luxury SUV"),
	ElectricCrossover UMETA(DisplayName = "Electric Crossover"),
	OffroadBuggy UMETA(DisplayName = "Offroad Buggy"),
	PatrolCruiser UMETA(DisplayName = "Patrol Cruiser"),
	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class ECountyVehicleFuelType : uint8
{
	Gasoline UMETA(DisplayName = "Gasoline"),
	Diesel UMETA(DisplayName = "Diesel"),
	Electric UMETA(DisplayName = "Electric"),
	Hybrid UMETA(DisplayName = "Hybrid"),
	Count UMETA(Hidden)
};

UENUM(BlueprintType)
enum class ECountyVehicleDrivetrain : uint8
{
	FWD UMETA(DisplayName = "Front-Wheel Drive"),
	RWD UMETA(DisplayName = "Rear-Wheel Drive"),
	AWD UMETA(DisplayName = "All-Wheel Drive"),
	FourWD UMETA(DisplayName = "4WD"),
	Count UMETA(Hidden)
};

/** Physical vehicle dimensions and collision bounds in centimeters. */
USTRUCT(BlueprintType)
struct FCountyVehicleDimensions
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Dimensions", meta=(ClampMin="100.0", Units="cm"))
	float LengthCm = 450.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Dimensions", meta=(ClampMin="100.0", Units="cm"))
	float WidthCm = 180.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Dimensions", meta=(ClampMin="50.0", Units="cm"))
	float HeightCm = 150.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Dimensions", meta=(ClampMin="200.0", Units="cm"))
	float WheelbaseCm = 270.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Dimensions", meta=(ClampMin="100.0", Units="cm"))
	float FrontTrackCm = 155.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Dimensions", meta=(ClampMin="100.0", Units="cm"))
	float RearTrackCm = 155.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Dimensions", meta=(ClampMin="10.0", Units="cm"))
	float GroundClearanceCm = 15.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Dimensions", meta=(ClampMin="10.0", Units="cm"))
	float FrontOverhangCm = 90.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Dimensions", meta=(ClampMin="10.0", Units="cm"))
	float RearOverhangCm = 90.0f;
};

/** Powertrain performance specifications. */
USTRUCT(BlueprintType)
struct FCountyVehiclePowertrainSpec
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="50", Units="HP"))
	int32 PeakHorsepower = 220;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="50", Units="Nm"))
	int32 PeakTorqueNm = 350;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="3000", Units="RPM"))
	int32 PeakPowerRPM = 5500;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="1000", Units="RPM"))
	int32 PeakTorqueRPM = 3000;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="4000", Units="RPM"))
	int32 RedlineRPM = 6500;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="1.0"))
	float FinalDriveRatio = 3.55f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain")
	int32 ForwardGearCount = 6;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="1.0"))
	float FirstGearRatio = 3.9f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="0.5", ClampMax="2.0"))
	float UpshiftRPMFraction = 0.90f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="0.2", ClampMax="0.8"))
	float DownshiftRPMFraction = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="0.05", ClampMax="1.0", Units="s"))
	float GearChangeTimeSeconds = 0.28f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Powertrain", meta=(ClampMin="5.0", Units="km/h"))
	float ReverseSpeedKmh = 25.0f;
};

/** Chassis and suspension tuning. */
USTRUCT(BlueprintType)
struct FCountyVehicleChassisSpec
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="800", Units="kg"))
	float CurbWeightKg = 1400;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="30", Units="%"))
	float FrontWeightDistributionPercent = 55;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="5000", Units="N/m"))
	float FrontSpringRate = 25000;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="5000", Units="N/m"))
	float RearSpringRate = 28000;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="100", Units="N/m/s"))
	float FrontDamperRate = 2500;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="100", Units="N/m/s"))
	float RearDamperRate = 2800;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="5.0", Units="cm"))
	float FrontRideHeightCm = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="5.0", Units="cm"))
	float RearRideHeightCm = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="10.0", Units="cm"))
	float MaxSuspensionTravelCm = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="1.0", Units="deg"))
	float MaxSteeringAngleDeg = 35.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="1.0"))
	float SteeringRatio = 16.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="500", Units="Nm/deg"))
	float FrontAntiRollBarStiffness = 2500;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Chassis", meta=(ClampMin="500", Units="Nm/deg"))
	float RearAntiRollBarStiffness = 2000;
};

/** Tire specifications. */
USTRUCT(BlueprintType)
struct FCountyVehicleTireSpec
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Tires", meta=(ClampMin="50", Units="cm"))
	float FrontTireRadiusCm = 32.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Tires", meta=(ClampMin="50", Units="cm"))
	float RearTireRadiusCm = 32.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Tires", meta=(ClampMin="10.0", Units="cm"))
	float FrontTireWidthCm = 20.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Tires", meta=(ClampMin="10.0", Units="cm"))
	float RearTireWidthCm = 20.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Tires", meta=(ClampMin="0.5"))
	float FrontTireFrictionMultiplier = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Tires", meta=(ClampMin="0.5"))
	float RearTireFrictionMultiplier = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Tires", meta=(ClampMin="0.1"))
	float FrontTireLoadSensitivity = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Tires", meta=(ClampMin="0.1"))
	float RearTireLoadSensitivity = 1.0f;
};

/** Fuel/energy consumption and capacity. */
USTRUCT(BlueprintType)
struct FCountyVehicleFuelSpec
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Fuel", meta=(ClampMin="10", Units="L or kWh"))
	float TankCapacity = 50.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Fuel", meta=(ClampMin="1.0", Units="L/100km or kWh/100km"))
	float CityConsumption = 9.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Fuel", meta=(ClampMin="1.0", Units="L/100km or kWh/100km"))
	float HighwayConsumption = 6.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Fuel", meta=(ClampMin="1.0", Units="L/100km or kWh/100km"))
	float CombinedConsumption = 7.8f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Fuel", meta=(ClampMin="0.1", Units="L/h or kWh/h"))
	float IdleConsumptionPerHour = 0.8f;
};

/** Performance targets. */
USTRUCT(BlueprintType)
struct FCountyVehiclePerformanceSpec
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Performance", meta=(ClampMin="50", Units="km/h"))
	float TopSpeedKmh = 200;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Performance", meta=(ClampMin="1.0", Units="s"))
	float ZeroTo100KmhSeconds = 8.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Performance", meta=(ClampMin="20", Units="m"))
	float BrakingDistance100To0M = 40;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Performance", meta=(ClampMin="30", Units="km/h"))
	float LateralAccelerationG = 0.85f;
};

/** Economy and business specifications. */
USTRUCT(BlueprintType)
struct FCountyVehicleEconomySpec
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="5000", Units="cents"))
	int64 BasePriceCents = 2500000;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="1000", Units="cents/year"))
	int64 AnnualMaintenanceCostCents = 80000;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="1000", Units="cents/year"))
	int64 AnnualInsuranceCostCents = 120000;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="0.0", ClampMax="1.0"))
	float DepreciationRatePerYear = 0.15f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="1"))
	int32 PassengerCapacity = 5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="50", Units="L"))
	int32 CargoCapacityLiters = 350;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="0", Units="kg"))
	int32 MaxPayloadKg = 500;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="0", Units="kg"))
	int32 TowingCapacityKg = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy")
	float CustomerDemandMultiplier = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="5000", Units="cents"))
	int64 WarrantyBaseCostCents = 150000;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="0"))
	int32 WarrantyDurationYears = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Economy", meta=(ClampMin="0"))
	int32 WarrantyMileageLimitKm = 100000;
};

/** Complete vehicle specification data asset. */
USTRUCT(BlueprintType)
struct FCountyVehicleSpecData
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Identity")
	FString VehicleId = TEXT("county.vehicle.compact");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Identity")
	FString DisplayName = TEXT("County Compact");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Identity")
	FString Manufacturer = TEXT("County Motors");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Identity")
	FString ModelYear = TEXT("2025");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Identity")
	ECountyVehicleClass VehicleClass = ECountyVehicleClass::CompactEconomy;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Identity")
	ECountyVehicleFuelType FuelType = ECountyVehicleFuelType::Gasoline;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Identity")
	ECountyVehicleDrivetrain Drivetrain = ECountyVehicleDrivetrain::FWD;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Identity")
	FString ChassisHint = TEXT("Sedan");

	/** Physical dimensions */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Specs")
	FCountyVehicleDimensions Dimensions;

	/** Powertrain */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Specs")
	FCountyVehiclePowertrainSpec Powertrain;

	/** Chassis and suspension */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Specs")
	FCountyVehicleChassisSpec Chassis;

	/** Tires */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Specs")
	FCountyVehicleTireSpec Tires;

	/** Fuel/energy */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Specs")
	FCountyVehicleFuelSpec Fuel;

	/** Performance targets */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Specs")
	FCountyVehiclePerformanceSpec Performance;

	/** Economy and business */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Specs")
	FCountyVehicleEconomySpec Economy;

	/** Asset references */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<USkeletalMesh> PhysicsSkeletalMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UStaticMesh> BodyMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UStaticMesh> InteriorMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UStaticMesh> SteeringWheelMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UStaticMesh> FrontWheelMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UStaticMesh> RearWheelMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UMaterialInterface> PaintMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UMaterialInterface> TrimMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UMaterialInterface> GlassMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UMaterialInterface> TireMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UCurveFloat> TorqueCurve;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Assets")
	TObjectPtr<UAnimSequence> SeatedDriverAnimation;

	/** Cockpit layout (driver seat, wheel, pedals in vehicle body frame) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit")
	FTransform DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(10.0f, -30.0f, 60.0f));

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit")
	TArray<FTransform> DriverExitTransforms;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector PelvisContact = FVector(0.0f, 0.0f, 22.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FTransform SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(55.0f, -30.0f, 115.0f));

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(ClampMin="15.0", ClampMax="50.0", Units="cm"))
	float SteeringWheelOutsideDiameterCm = 26.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector LeftPedalContact = FVector(80.0f, -50.0f, 50.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector RightPedalContact = FVector(70.0f, -20.0f, 50.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector LeftKneePole = FVector(35.0f, -35.0f, 85.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector RightKneePole = FVector(65.0f, -5.0f, 85.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector LeftElbowPole = FVector(18.0f, -68.0f, 100.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector RightElbowPole = FVector(18.0f, 8.0f, 100.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector LeftHandContact = FVector(-2.0f, -10.9f, 6.3f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector RightHandContact = FVector(-2.0f, 10.9f, 6.3f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector FootwellMinimum = FVector(35.0f, -75.0f, 25.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector FootwellMaximum = FVector(150.0f, 20.0f, 130.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector DriverLegsMinimum = FVector(-30.0f, -85.0f, 25.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector DriverLegsMaximum = FVector(165.0f, 25.0f, 165.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector CabinMinimum = FVector(-45.0f, -125.0f, 25.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cockpit", meta=(Units="cm"))
	FVector CabinMaximum = FVector(180.0f, 40.0f, 175.0f);

	/** Camera positions */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cameras")
	FVector CockpitCameraLocation = FVector(25.0f, -30.0f, 145.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cameras")
	FRotator CockpitCameraRotation = FRotator(-18.0f, 0.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cameras")
	FVector ChaseCameraLocation = FVector(0.0f, 0.0f, 140.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cameras")
	FRotator ChaseCameraRotation = FRotator(-12.0f, 0.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cameras", meta=(ClampMin="100.0", Units="cm"))
	float ChaseCameraArmLength = 500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Cameras", meta=(ClampMin="0.0", Units="cm"))
	float ChaseCameraSocketOffsetZ = 80.0f;
};

/** Runtime vehicle state for persistence. */
USTRUCT(BlueprintType)
struct FCountyVehicleRuntimeState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	FGuid VehicleInstanceId;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	FString VehicleSpecId;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	FString OwnerId;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	FTransform WorldTransform;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	float FuelLevel = 1.0f;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	float ConditionBps = 10000;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	int64 OdometerKm = 0;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	int32 CurrentGear = 0;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	bool bIsParked = true;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	bool bEngineRunning = false;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	FLinearColor CurrentPaintColor = FLinearColor(0.7f, 0.7f, 0.7f, 1.0f);

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	TArray<FString> ServiceHistory;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	int64 LastServiceOdometerKm = 0;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	float FrontTireWear = 0.0f;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	float RearTireWear = 0.0f;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	float BrakeWear = 0.0f;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Vehicle|Runtime")
	float BatteryHealth = 1.0f;
};

/** Vehicle purchase record for dealership inventory. */
USTRUCT(BlueprintType)
struct FCountyDealershipVehicleRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FGuid InstanceId;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FString SpecId;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FString DisplayName;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	int64 AcquisitionCostCents;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	int64 AskingPriceCents;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FLinearColor PaintColor;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	int32 VariantIndex;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FString ChassisHint;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FCountyVehicleRuntimeState RuntimeState;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	bool bIsForSale = true;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	bool bIsOnDisplay = false;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FVector DisplayLocation;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FRotator DisplayRotation;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FString SaleStatus; // "Available", "Reserved", "Sold", "Trade-In"

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FString CustomerId; // If reserved/sold

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FDateTime AcquisitionDate;

	UPROPERTY(BlueprintReadWrite, SaveGame, Category="Dealership|Vehicle")
	FDateTime SaleDate;
};

