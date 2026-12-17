// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyElectricCrossover.h"

ACountyElectricCrossover::ACountyElectricCrossover()
{
	ConfigureEVSpec();
}

void ACountyElectricCrossover::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureEVSpec();
}

void ACountyElectricCrossover::ConfigureEVSpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.electric_crossover");
		VehicleSpec.DisplayName = TEXT("County Volt");
		VehicleSpec.Manufacturer = TEXT("County Motors - Electric Division");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::ElectricCrossover;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Electric;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::AWD; // Dual motor
		VehicleSpec.ChassisHint = TEXT("SUV");

		// Dimensions - Compact electric crossover ~4.4m
		VehicleSpec.Dimensions.LengthCm = 440.0f;
		VehicleSpec.Dimensions.WidthCm = 182.0f;
		VehicleSpec.Dimensions.HeightCm = 162.0f;
		VehicleSpec.Dimensions.WheelbaseCm = 270.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 158.0f;
		VehicleSpec.Dimensions.RearTrackCm = 157.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 17.0f;
		VehicleSpec.Dimensions.FrontOverhangCm = 85.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 85.0f;

		// Powertrain - Dual Motor AWD Electric
		VehicleSpec.Powertrain.PeakHorsepower = 300; // Combined
		VehicleSpec.Powertrain.PeakTorqueNm = 500; // Instant torque
		VehicleSpec.Powertrain.PeakPowerRPM = 12000; // Motor RPM
		VehicleSpec.Powertrain.PeakTorqueRPM = 0; // Instant from 0 RPM
		VehicleSpec.Powertrain.RedlineRPM = 16000;
		VehicleSpec.Powertrain.FinalDriveRatio = 9.5f; // Single speed reduction
		VehicleSpec.Powertrain.ForwardGearCount = 1; // Single speed
		VehicleSpec.Powertrain.FirstGearRatio = 9.5f;
		VehicleSpec.Powertrain.UpshiftRPMFraction = 1.0f; // N/A
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.0f; // N/A
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.0f; // Instant

		// Chassis - Skateboard platform, low CG
		VehicleSpec.Chassis.CurbWeightKg = 1850; // Battery weight
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 48;
		VehicleSpec.Chassis.FrontSpringRate = 28000;
		VehicleSpec.Chassis.RearSpringRate = 32000;
		VehicleSpec.Chassis.FrontDamperRate = 3000;
		VehicleSpec.Chassis.RearDamperRate = 3500;
		VehicleSpec.Chassis.FrontRideHeightCm = 17.0f;
		VehicleSpec.Chassis.RearRideHeightCm = 17.5f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 11.0f;
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 35.0f;
		VehicleSpec.Chassis.SteeringRatio = 15.0f;
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 2500;
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 3000;

		// Tires - 235/55 R19 Low Rolling Resistance
		VehicleSpec.Tires.FrontTireRadiusCm = 34.5f;
		VehicleSpec.Tires.RearTireRadiusCm = 34.5f;
		VehicleSpec.Tires.FrontTireWidthCm = 23.5f;
		VehicleSpec.Tires.RearTireWidthCm = 23.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.0f;
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.0f;

		// Energy - 75 kWh battery
		VehicleSpec.Fuel.TankCapacity = 75.0f; // kWh
		VehicleSpec.Fuel.CityConsumption = 16.5f; // kWh/100km
		VehicleSpec.Fuel.HighwayConsumption = 19.5f;
		VehicleSpec.Fuel.CombinedConsumption = 17.8f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 0.2f; // Very low for EV

		// Performance
		VehicleSpec.Performance.TopSpeedKmh = 180; // Limited for range
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 5.2f;
		VehicleSpec.Performance.BrakingDistance100To0M = 35; // Regen helps
		VehicleSpec.Performance.LateralAccelerationG = 0.90f;

		// Economy
		VehicleSpec.Economy.BasePriceCents = 4200000; // $42,000
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 35000; // Much lower for EV
		VehicleSpec.Economy.AnnualInsuranceCostCents = 130000;
		VehicleSpec.Economy.DepreciationRatePerYear = 0.22f; // EV depreciation
		VehicleSpec.Economy.PassengerCapacity = 5;
		VehicleSpec.Economy.CargoCapacityLiters = 550; // Frunk + trunk
		VehicleSpec.Economy.MaxPayloadKg = 450;
		VehicleSpec.Economy.TowingCapacityKg = 0;
		VehicleSpec.Economy.CustomerDemandMultiplier = 1.15f; // Growing EV market
		VehicleSpec.Economy.WarrantyBaseCostCents = 150000; // Battery warranty included
		VehicleSpec.Economy.WarrantyDurationYears = 8; // Battery warranty
		VehicleSpec.Economy.WarrantyMileageLimitKm = 160000;

		// Cockpit - EV specific (no transmission tunnel)
		VehicleSpec.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(10.0f, -28.0f, 62.0f));
		VehicleSpec.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(10.0f, -215.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(10.0f, 215.0f, 0.0f)) };
		VehicleSpec.PelvisContact = FVector(0.0f, 0.0f, 21.0f);
		VehicleSpec.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(55.0f, -28.0f, 115.0f));
		VehicleSpec.SteeringWheelOutsideDiameterCm = 25.5f;
		VehicleSpec.LeftPedalContact = FVector(78.0f, -45.0f, 50.0f);
		VehicleSpec.RightPedalContact = FVector(78.0f, -20.0f, 50.0f); // Single pedal driving position
		VehicleSpec.LeftKneePole = FVector(32.0f, -30.0f, 85.0f);
		VehicleSpec.RightKneePole = FVector(58.0f, -5.0f, 85.0f);
		VehicleSpec.LeftElbowPole = FVector(18.0f, -62.0f, 100.0f);
		VehicleSpec.RightElbowPole = FVector(18.0f, 8.0f, 100.0f);
		VehicleSpec.LeftHandContact = FVector(-2.0f, -10.0f, 6.0f);
		VehicleSpec.RightHandContact = FVector(-2.0f, 10.0f, 6.0f);
		VehicleSpec.FootwellMinimum = FVector(30.0f, -70.0f, 22.0f);
		VehicleSpec.FootwellMaximum = FVector(150.0f, 18.0f, 125.0f);
		VehicleSpec.DriverLegsMinimum = FVector(-25.0f, -80.0f, 22.0f);
		VehicleSpec.DriverLegsMaximum = FVector(155.0f, 22.0f, 155.0f);
		VehicleSpec.CabinMinimum = FVector(-40.0f, -120.0f, 22.0f);
		VehicleSpec.CabinMaximum = FVector(175.0f, 38.0f, 175.0f);

		// Cameras
		VehicleSpec.CockpitCameraLocation = FVector(25.0f, -28.0f, 145.0f);
		VehicleSpec.CockpitCameraRotation = FRotator(-18.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraLocation = FVector(0.0f, 0.0f, 140.0f);
		VehicleSpec.ChaseCameraRotation = FRotator(-12.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraArmLength = 500.0f;
		VehicleSpec.ChaseCameraSocketOffsetZ = 80.0f;

		ApplyVehicleSpec();
	}
}
