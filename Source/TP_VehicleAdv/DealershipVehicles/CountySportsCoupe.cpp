// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountySportsCoupe.h"

ACountySportsCoupe::ACountySportsCoupe()
{
	ConfigureSportsSpec();
}

void ACountySportsCoupe::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureSportsSpec();
}

void ACountySportsCoupe::ConfigureSportsSpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.sports_coupe");
		VehicleSpec.DisplayName = TEXT("County Raptor");
		VehicleSpec.Manufacturer = TEXT("County Motors - Performance Division");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::SportsCoupe;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Gasoline;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::RWD;
		VehicleSpec.ChassisHint = TEXT("SportsCar");

		// Dimensions - Low, wide sports car ~4.4m
		VehicleSpec.Dimensions.LengthCm = 440.0f;
		VehicleSpec.Dimensions.WidthCm = 188.0f;
		VehicleSpec.Dimensions.HeightCm = 128.0f;
		VehicleSpec.Dimensions.WheelbaseCm = 260.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 160.0f;
		VehicleSpec.Dimensions.RearTrackCm = 162.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 11.0f;
		VehicleSpec.Dimensions.FrontOverhangCm = 88.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 92.0f;

		// Powertrain - 2.0L High-Output Turbo 4-cyl
		VehicleSpec.Powertrain.PeakHorsepower = 320;
		VehicleSpec.Powertrain.PeakTorqueNm = 420;
		VehicleSpec.Powertrain.PeakPowerRPM = 6500;
		VehicleSpec.Powertrain.PeakTorqueRPM = 3000;
		VehicleSpec.Powertrain.RedlineRPM = 7200;
		VehicleSpec.Powertrain.FinalDriveRatio = 3.73f;
		VehicleSpec.Powertrain.ForwardGearCount = 6; // Manual-like feel in auto
		VehicleSpec.Powertrain.FirstGearRatio = 3.5f;
		VehicleSpec.Powertrain.UpshiftRPMFraction = 0.95f;
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.50f;
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.18f;

		// Chassis - Light, stiff, RWD
		VehicleSpec.Chassis.CurbWeightKg = 1420;
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 51;
		VehicleSpec.Chassis.FrontSpringRate = 45000;
		VehicleSpec.Chassis.RearSpringRate = 48000;
		VehicleSpec.Chassis.FrontDamperRate = 4500;
		VehicleSpec.Chassis.RearDamperRate = 4800;
		VehicleSpec.Chassis.FrontRideHeightCm = 11.0f;
		VehicleSpec.Chassis.RearRideHeightCm = 11.5f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 8.0f;
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 32.0f;
		VehicleSpec.Chassis.SteeringRatio = 13.0f;
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 4000;
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 4200;

		// Tires - 255/35 R19 front, 275/35 R19 rear (staggered)
		VehicleSpec.Tires.FrontTireRadiusCm = 33.0f;
		VehicleSpec.Tires.RearTireRadiusCm = 33.0f;
		VehicleSpec.Tires.FrontTireWidthCm = 25.5f;
		VehicleSpec.Tires.RearTireWidthCm = 27.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.15f;
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.15f;

		// Fuel - 50L
		VehicleSpec.Fuel.TankCapacity = 50.0f;
		VehicleSpec.Fuel.CityConsumption = 11.5f;
		VehicleSpec.Fuel.HighwayConsumption = 7.0f;
		VehicleSpec.Fuel.CombinedConsumption = 8.8f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 0.9f;

		// Performance
		VehicleSpec.Performance.TopSpeedKmh = 270;
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 4.6f;
		VehicleSpec.Performance.BrakingDistance100To0M = 33;
		VehicleSpec.Performance.LateralAccelerationG = 1.05f;

		// Economy
		VehicleSpec.Economy.BasePriceCents = 4800000; // $48,000
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 120000;
		VehicleSpec.Economy.AnnualInsuranceCostCents = 200000;
		VehicleSpec.Economy.DepreciationRatePerYear = 0.12f; // Sports cars hold value better
		VehicleSpec.Economy.PassengerCapacity = 2;
		VehicleSpec.Economy.CargoCapacityLiters = 280;
		VehicleSpec.Economy.MaxPayloadKg = 250;
		VehicleSpec.Economy.TowingCapacityKg = 0;
		VehicleSpec.Economy.CustomerDemandMultiplier = 0.8f;
		VehicleSpec.Economy.WarrantyBaseCostCents = 250000;
		VehicleSpec.Economy.WarrantyDurationYears = 3;
		VehicleSpec.Economy.WarrantyMileageLimitKm = 60000;

		// Cockpit - Low, driver-focused
		VehicleSpec.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(8.0f, -28.0f, 48.0f));
		VehicleSpec.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(8.0f, -210.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(8.0f, 210.0f, 0.0f)) };
		VehicleSpec.PelvisContact = FVector(0.0f, 0.0f, 18.0f);
		VehicleSpec.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(52.0f, -28.0f, 105.0f));
		VehicleSpec.SteeringWheelOutsideDiameterCm = 25.5f;
		VehicleSpec.LeftPedalContact = FVector(75.0f, -45.0f, 45.0f);
		VehicleSpec.RightPedalContact = FVector(70.0f, -18.0f, 45.0f);
		VehicleSpec.LeftKneePole = FVector(28.0f, -28.0f, 75.0f);
		VehicleSpec.RightKneePole = FVector(50.0f, -5.0f, 75.0f);
		VehicleSpec.LeftElbowPole = FVector(12.0f, -58.0f, 92.0f);
		VehicleSpec.RightElbowPole = FVector(12.0f, 5.0f, 92.0f);
		VehicleSpec.LeftHandContact = FVector(-2.0f, -10.0f, 6.0f);
		VehicleSpec.RightHandContact = FVector(-2.0f, 10.0f, 6.0f);
		VehicleSpec.FootwellMinimum = FVector(30.0f, -65.0f, 20.0f);
		VehicleSpec.FootwellMaximum = FVector(135.0f, 15.0f, 120.0f);
		VehicleSpec.DriverLegsMinimum = FVector(-25.0f, -75.0f, 20.0f);
		VehicleSpec.DriverLegsMaximum = FVector(145.0f, 20.0f, 145.0f);
		VehicleSpec.CabinMinimum = FVector(-40.0f, -110.0f, 20.0f);
		VehicleSpec.CabinMaximum = FVector(160.0f, 35.0f, 155.0f);

		// Cameras
		VehicleSpec.CockpitCameraLocation = FVector(20.0f, -28.0f, 130.0f);
		VehicleSpec.CockpitCameraRotation = FRotator(-22.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraLocation = FVector(0.0f, 0.0f, 120.0f);
		VehicleSpec.ChaseCameraRotation = FRotator(-15.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraArmLength = 450.0f;
		VehicleSpec.ChaseCameraSocketOffsetZ = 70.0f;

		ApplyVehicleSpec();
	}
}
