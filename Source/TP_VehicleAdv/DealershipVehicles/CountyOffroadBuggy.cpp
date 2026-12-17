// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyOffroadBuggy.h"

ACountyOffroadBuggy::ACountyOffroadBuggy()
{
	ConfigureBuggySpec();
}

void ACountyOffroadBuggy::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureBuggySpec();
}

void ACountyOffroadBuggy::ConfigureBuggySpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.offroad_buggy");
		VehicleSpec.DisplayName = TEXT("County Trailblazer");
		VehicleSpec.Manufacturer = TEXT("County Motors - Adventure Division");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::OffroadBuggy;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Gasoline;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::FourWD;
		VehicleSpec.ChassisHint = TEXT("OffroadBuggy");

		// Dimensions - Compact off-roader ~3.8m
		VehicleSpec.Dimensions.LengthCm = 380.0f;
		VehicleSpec.Dimensions.WidthCm = 175.0f;
		VehicleSpec.Dimensions.HeightCm = 185.0f;
		VehicleSpec.Dimensions.WheelbaseCm = 240.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 155.0f;
		VehicleSpec.Dimensions.RearTrackCm = 155.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 28.0f;
		VehicleSpec.Dimensions.FrontOverhangCm = 70.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 70.0f;

		// Powertrain - 1.5L Turbo + Electric Motor (Mild Hybrid)
		VehicleSpec.Powertrain.PeakHorsepower = 180;
		VehicleSpec.Powertrain.PeakTorqueNm = 320;
		VehicleSpec.Powertrain.PeakPowerRPM = 5500;
		VehicleSpec.Powertrain.PeakTorqueRPM = 2000;
		VehicleSpec.Powertrain.RedlineRPM = 6200;
		VehicleSpec.Powertrain.FinalDriveRatio = 4.56f;
		VehicleSpec.Powertrain.ForwardGearCount = 8;
		VehicleSpec.Powertrain.FirstGearRatio = 5.0f;
		VehicleSpec.Powertrain.UpshiftRPMFraction = 0.85f;
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.40f;
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.30f;

		// Chassis - Body-on-frame, high clearance
		VehicleSpec.Chassis.CurbWeightKg = 1450;
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 52;
		VehicleSpec.Chassis.FrontSpringRate = 25000;
		VehicleSpec.Chassis.RearSpringRate = 28000;
		VehicleSpec.Chassis.FrontDamperRate = 3000;
		VehicleSpec.Chassis.RearDamperRate = 3500;
		VehicleSpec.Chassis.FrontRideHeightCm = 28.0f;
		VehicleSpec.Chassis.RearRideHeightCm = 30.0f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 20.0f;
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 40.0f;
		VehicleSpec.Chassis.SteeringRatio = 16.0f;
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 1500; // Disconnectable
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 1200;

		// Tires - 33" All-Terrain
		VehicleSpec.Tires.FrontTireRadiusCm = 42.0f;
		VehicleSpec.Tires.RearTireRadiusCm = 42.0f;
		VehicleSpec.Tires.FrontTireWidthCm = 25.5f;
		VehicleSpec.Tires.RearTireWidthCm = 25.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.2f; // Off-road compound
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.2f;

		// Fuel - 50L
		VehicleSpec.Fuel.TankCapacity = 50.0f;
		VehicleSpec.Fuel.CityConsumption = 12.5f;
		VehicleSpec.Fuel.HighwayConsumption = 10.5f;
		VehicleSpec.Fuel.CombinedConsumption = 11.2f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 0.9f;

		// Performance
		VehicleSpec.Performance.TopSpeedKmh = 160;
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 8.5f;
		VehicleSpec.Performance.BrakingDistance100To0M = 40;
		VehicleSpec.Performance.LateralAccelerationG = 0.75f; // On pavement

		// Economy
		VehicleSpec.Economy.BasePriceCents = 3800000; // $38,000
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 90000;
		VehicleSpec.Economy.AnnualInsuranceCostCents = 130000;
		VehicleSpec.Economy.DepreciationRatePerYear = 0.10f; // Holds value well
		VehicleSpec.Economy.PassengerCapacity = 4;
		VehicleSpec.Economy.CargoCapacityLiters = 800; // With rear seats folded
		VehicleSpec.Economy.MaxPayloadKg = 500;
		VehicleSpec.Economy.TowingCapacityKg = 2000;
		VehicleSpec.Economy.CustomerDemandMultiplier = 0.9f;
		VehicleSpec.Economy.WarrantyBaseCostCents = 180000;
		VehicleSpec.Economy.WarrantyDurationYears = 3;
		VehicleSpec.Economy.WarrantyMileageLimitKm = 80000;

		// Cockpit - High, upright seating
		VehicleSpec.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(10.0f, -28.0f, 78.0f));
		VehicleSpec.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(10.0f, -200.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(10.0f, 200.0f, 0.0f)) };
		VehicleSpec.PelvisContact = FVector(0.0f, 0.0f, 25.0f);
		VehicleSpec.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(55.0f, -28.0f, 125.0f));
		VehicleSpec.SteeringWheelOutsideDiameterCm = 27.0f;
		VehicleSpec.LeftPedalContact = FVector(80.0f, -45.0f, 55.0f);
		VehicleSpec.RightPedalContact = FVector(75.0f, -18.0f, 55.0f);
		VehicleSpec.LeftKneePole = FVector(35.0f, -30.0f, 95.0f);
		VehicleSpec.RightKneePole = FVector(60.0f, -5.0f, 95.0f);
		VehicleSpec.LeftElbowPole = FVector(20.0f, -62.0f, 105.0f);
		VehicleSpec.RightElbowPole = FVector(20.0f, 5.0f, 105.0f);
		VehicleSpec.LeftHandContact = FVector(-2.0f, -10.5f, 6.3f);
		VehicleSpec.RightHandContact = FVector(-2.0f, 10.5f, 6.3f);
		VehicleSpec.FootwellMinimum = FVector(35.0f, -75.0f, 30.0f);
		VehicleSpec.FootwellMaximum = FVector(155.0f, 22.0f, 145.0f);
		VehicleSpec.DriverLegsMinimum = FVector(-30.0f, -85.0f, 30.0f);
		VehicleSpec.DriverLegsMaximum = FVector(165.0f, 25.0f, 175.0f);
		VehicleSpec.CabinMinimum = FVector(-40.0f, -120.0f, 30.0f);
		VehicleSpec.CabinMaximum = FVector(180.0f, 40.0f, 190.0f);

		// Cameras
		VehicleSpec.CockpitCameraLocation = FVector(25.0f, -28.0f, 160.0f);
		VehicleSpec.CockpitCameraRotation = FRotator(-12.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraLocation = FVector(0.0f, 0.0f, 160.0f);
		VehicleSpec.ChaseCameraRotation = FRotator(-8.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraArmLength = 550.0f;
		VehicleSpec.ChaseCameraSocketOffsetZ = 95.0f;

		ApplyVehicleSpec();
	}
}
