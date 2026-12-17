// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyLuxurySedan.h"

ACountyLuxurySedan::ACountyLuxurySedan()
{
	ConfigureLuxurySpec();
}

void ACountyLuxurySedan::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureLuxurySpec();
}

void ACountyLuxurySedan::ConfigureLuxurySpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.luxury_sedan");
		VehicleSpec.DisplayName = TEXT("County Sovereign");
		VehicleSpec.Manufacturer = TEXT("County Motors - Prestige Division");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::LuxurySedan;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Gasoline;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::AWD;
		VehicleSpec.ChassisHint = TEXT("Sedan");

		// Dimensions - Full-size luxury ~5.0m
		VehicleSpec.Dimensions.LengthCm = 505.0f;
		VehicleSpec.Dimensions.WidthCm = 190.0f;
		VehicleSpec.Dimensions.HeightCm = 148.0f;
		VehicleSpec.Dimensions.WheelbaseCm = 300.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 162.0f;
		VehicleSpec.Dimensions.RearTrackCm = 161.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 14.0f;
		VehicleSpec.Dimensions.FrontOverhangCm = 105.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 100.0f;

		// Powertrain - 3.0L Twin-Turbo V6
		VehicleSpec.Powertrain.PeakHorsepower = 400;
		VehicleSpec.Powertrain.PeakTorqueNm = 550;
		VehicleSpec.Powertrain.PeakPowerRPM = 5800;
		VehicleSpec.Powertrain.PeakTorqueRPM = 1800;
		VehicleSpec.Powertrain.RedlineRPM = 6500;
		VehicleSpec.Powertrain.FinalDriveRatio = 3.31f;
		VehicleSpec.Powertrain.ForwardGearCount = 9;
		VehicleSpec.Powertrain.FirstGearRatio = 5.0f;
		VehicleSpec.Powertrain.UpshiftRPMFraction = 0.85f;
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.45f;
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.22f;

		// Chassis - Heavier, luxury-tuned
		VehicleSpec.Chassis.CurbWeightKg = 1950;
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 52;
		VehicleSpec.Chassis.FrontSpringRate = 32000;
		VehicleSpec.Chassis.RearSpringRate = 30000;
		VehicleSpec.Chassis.FrontDamperRate = 3500;
		VehicleSpec.Chassis.RearDamperRate = 3200;
		VehicleSpec.Chassis.FrontRideHeightCm = 14.0f;
		VehicleSpec.Chassis.RearRideHeightCm = 14.0f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 11.0f;
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 33.0f;
		VehicleSpec.Chassis.SteeringRatio = 14.5f;
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 3000;
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 2800;

		// Tires - 245/45 R19
		VehicleSpec.Tires.FrontTireRadiusCm = 34.0f;
		VehicleSpec.Tires.RearTireRadiusCm = 34.0f;
		VehicleSpec.Tires.FrontTireWidthCm = 24.5f;
		VehicleSpec.Tires.RearTireWidthCm = 24.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.1f;
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.1f;

		// Fuel - 70L
		VehicleSpec.Fuel.TankCapacity = 70.0f;
		VehicleSpec.Fuel.CityConsumption = 12.5f;
		VehicleSpec.Fuel.HighwayConsumption = 7.8f;
		VehicleSpec.Fuel.CombinedConsumption = 9.5f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 1.0f;

		// Performance
		VehicleSpec.Performance.TopSpeedKmh = 250; // Limited
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 4.9f;
		VehicleSpec.Performance.BrakingDistance100To0M = 34;
		VehicleSpec.Performance.LateralAccelerationG = 0.92f;

		// Economy
		VehicleSpec.Economy.BasePriceCents = 6500000; // $65,000
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 150000;
		VehicleSpec.Economy.AnnualInsuranceCostCents = 250000;
		VehicleSpec.Economy.DepreciationRatePerYear = 0.20f;
		VehicleSpec.Economy.PassengerCapacity = 5;
		VehicleSpec.Economy.CargoCapacityLiters = 450;
		VehicleSpec.Economy.MaxPayloadKg = 550;
		VehicleSpec.Economy.TowingCapacityKg = 0;
		VehicleSpec.Economy.CustomerDemandMultiplier = 0.6f; // Niche luxury market
		VehicleSpec.Economy.WarrantyBaseCostCents = 350000;
		VehicleSpec.Economy.WarrantyDurationYears = 4;
		VehicleSpec.Economy.WarrantyMileageLimitKm = 80000;

		// Cockpit - Luxury dimensions
		VehicleSpec.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(15.0f, -32.0f, 62.0f));
		VehicleSpec.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(15.0f, -240.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(15.0f, 240.0f, 0.0f)) };
		VehicleSpec.PelvisContact = FVector(0.0f, 0.0f, 23.0f);
		VehicleSpec.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(65.0f, -32.0f, 120.0f));
		VehicleSpec.SteeringWheelOutsideDiameterCm = 27.0f;
		VehicleSpec.LeftPedalContact = FVector(90.0f, -52.0f, 55.0f);
		VehicleSpec.RightPedalContact = FVector(85.0f, -22.0f, 55.0f);
		VehicleSpec.LeftKneePole = FVector(40.0f, -35.0f, 92.0f);
		VehicleSpec.RightKneePole = FVector(65.0f, -10.0f, 92.0f);
		VehicleSpec.LeftElbowPole = FVector(25.0f, -70.0f, 108.0f);
		VehicleSpec.RightElbowPole = FVector(25.0f, 10.0f, 108.0f);
		VehicleSpec.LeftHandContact = FVector(-2.0f, -11.0f, 6.5f);
		VehicleSpec.RightHandContact = FVector(-2.0f, 11.0f, 6.5f);
		VehicleSpec.FootwellMinimum = FVector(40.0f, -80.0f, 28.0f);
		VehicleSpec.FootwellMaximum = FVector(170.0f, 25.0f, 145.0f);
		VehicleSpec.DriverLegsMinimum = FVector(-35.0f, -90.0f, 28.0f);
		VehicleSpec.DriverLegsMaximum = FVector(185.0f, 30.0f, 180.0f);
		VehicleSpec.CabinMinimum = FVector(-50.0f, -130.0f, 28.0f);
		VehicleSpec.CabinMaximum = FVector(200.0f, 45.0f, 190.0f);

		// Cameras
		VehicleSpec.CockpitCameraLocation = FVector(32.0f, -32.0f, 150.0f);
		VehicleSpec.CockpitCameraRotation = FRotator(-16.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraLocation = FVector(0.0f, 0.0f, 150.0f);
		VehicleSpec.ChaseCameraRotation = FRotator(-10.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraArmLength = 580.0f;
		VehicleSpec.ChaseCameraSocketOffsetZ = 95.0f;

		ApplyVehicleSpec();
	}
}
