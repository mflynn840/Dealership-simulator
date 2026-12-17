// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyCompactHatchback.h"
#include "UObject/ConstructorHelpers.h"

ACountyCompactHatchback::ACountyCompactHatchback()
{
	ConfigureCompactSpec();
}

void ACountyCompactHatchback::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureCompactSpec();
}

void ACountyCompactHatchback::ConfigureCompactSpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.compact_hatchback");
		VehicleSpec.DisplayName = TEXT("County Compact");
		VehicleSpec.Manufacturer = TEXT("County Motors");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::CompactEconomy;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Gasoline;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::FWD;
		VehicleSpec.ChassisHint = TEXT("Sedan");

		// Dimensions (cm) - Compact hatchback ~4.1m length
		VehicleSpec.Dimensions.LengthCm = 410.0f;
		VehicleSpec.Dimensions.WidthCm = 175.0f;
		VehicleSpec.Dimensions.HeightCm = 148.0f;
		VehicleSpec.Dimensions.WheelbaseCm = 255.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 152.0f;
		VehicleSpec.Dimensions.RearTrackCm = 151.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 14.0f;
		VehicleSpec.Dimensions.FrontOverhangCm = 82.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 73.0f;

		// Powertrain - 1.5L naturally aspirated 4-cylinder
		VehicleSpec.Powertrain.PeakHorsepower = 115;
		VehicleSpec.Powertrain.PeakTorqueNm = 150;
		VehicleSpec.Powertrain.PeakPowerRPM = 6000;
		VehicleSpec.Powertrain.PeakTorqueRPM = 4000;
		VehicleSpec.Powertrain.RedlineRPM = 6500;
		VehicleSpec.Powertrain.FinalDriveRatio = 4.1f;
		VehicleSpec.Powertrain.ForwardGearCount = 6;
		VehicleSpec.Powertrain.FirstGearRatio = 3.73f;
		VehicleSpec.Powertrain.UpshiftRPMFraction = 0.92f;
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.40f;
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.35f;

		// Chassis - Lightweight compact
		VehicleSpec.Chassis.CurbWeightKg = 1150;
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 60;
		VehicleSpec.Chassis.FrontSpringRate = 22000;
		VehicleSpec.Chassis.RearSpringRate = 20000;
		VehicleSpec.Chassis.FrontDamperRate = 2000;
		VehicleSpec.Chassis.RearDamperRate = 1800;
		VehicleSpec.Chassis.FrontRideHeightCm = 13.0f;
		VehicleSpec.Chassis.RearRideHeightCm = 13.5f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 9.0f;
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 36.0f;
		VehicleSpec.Chassis.SteeringRatio = 15.5f;
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 1800;
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 1200;

		// Tires - 195/60 R15
		VehicleSpec.Tires.FrontTireRadiusCm = 29.5f;
		VehicleSpec.Tires.RearTireRadiusCm = 29.5f;
		VehicleSpec.Tires.FrontTireWidthCm = 19.5f;
		VehicleSpec.Tires.RearTireWidthCm = 19.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.0f;
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.0f;
		VehicleSpec.Tires.FrontTireLoadSensitivity = 1.0f;
		VehicleSpec.Tires.RearTireLoadSensitivity = 1.0f;

		// Fuel - 40L tank, efficient
		VehicleSpec.Fuel.TankCapacity = 40.0f;
		VehicleSpec.Fuel.CityConsumption = 7.5f;
		VehicleSpec.Fuel.HighwayConsumption = 5.2f;
		VehicleSpec.Fuel.CombinedConsumption = 6.1f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 0.6f;

		// Performance
		VehicleSpec.Performance.TopSpeedKmh = 185;
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 10.5f;
		VehicleSpec.Performance.BrakingDistance100To0M = 38;
		VehicleSpec.Performance.LateralAccelerationG = 0.82f;

		// Economy
		VehicleSpec.Economy.BasePriceCents = 1850000; // $18,500
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 55000;
		VehicleSpec.Economy.AnnualInsuranceCostCents = 90000;
		VehicleSpec.Economy.DepreciationRatePerYear = 0.18f;
		VehicleSpec.Economy.PassengerCapacity = 5;
		VehicleSpec.Economy.CargoCapacityLiters = 320;
		VehicleSpec.Economy.MaxPayloadKg = 450;
		VehicleSpec.Economy.TowingCapacityKg = 800;
		VehicleSpec.Economy.CustomerDemandMultiplier = 1.2f; // High demand for economy cars
		VehicleSpec.Economy.WarrantyBaseCostCents = 120000;
		VehicleSpec.Economy.WarrantyDurationYears = 3;
		VehicleSpec.Economy.WarrantyMileageLimitKm = 60000;

		// Cockpit - Compact dimensions
		VehicleSpec.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(5.0f, -28.0f, 55.0f));
		VehicleSpec.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(5.0f, -200.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(5.0f, 200.0f, 0.0f)) };
		VehicleSpec.PelvisContact = FVector(0.0f, 0.0f, 20.0f);
		VehicleSpec.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(50.0f, -28.0f, 110.0f));
		VehicleSpec.SteeringWheelOutsideDiameterCm = 25.0f;
		VehicleSpec.LeftPedalContact = FVector(70.0f, -45.0f, 48.0f);
		VehicleSpec.RightPedalContact = FVector(65.0f, -18.0f, 48.0f);
		VehicleSpec.LeftKneePole = FVector(30.0f, -30.0f, 80.0f);
		VehicleSpec.RightKneePole = FVector(55.0f, -5.0f, 80.0f);
		VehicleSpec.LeftElbowPole = FVector(15.0f, -60.0f, 95.0f);
		VehicleSpec.RightElbowPole = FVector(15.0f, 5.0f, 95.0f);
		VehicleSpec.LeftHandContact = FVector(-2.0f, -10.0f, 6.0f);
		VehicleSpec.RightHandContact = FVector(-2.0f, 10.0f, 6.0f);
		VehicleSpec.FootwellMinimum = FVector(30.0f, -70.0f, 22.0f);
		VehicleSpec.FootwellMaximum = FVector(140.0f, 18.0f, 125.0f);
		VehicleSpec.DriverLegsMinimum = FVector(-25.0f, -80.0f, 22.0f);
		VehicleSpec.DriverLegsMaximum = FVector(150.0f, 22.0f, 155.0f);
		VehicleSpec.CabinMinimum = FVector(-40.0f, -120.0f, 22.0f);
		VehicleSpec.CabinMaximum = FVector(170.0f, 38.0f, 170.0f);

		// Cameras
		VehicleSpec.CockpitCameraLocation = FVector(22.0f, -28.0f, 140.0f);
		VehicleSpec.CockpitCameraRotation = FRotator(-20.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraLocation = FVector(0.0f, 0.0f, 135.0f);
		VehicleSpec.ChaseCameraRotation = FRotator(-14.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraArmLength = 480.0f;
		VehicleSpec.ChaseCameraSocketOffsetZ = 75.0f;

		ApplyVehicleSpec();
	}
}
