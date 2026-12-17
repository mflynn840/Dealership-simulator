// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyHypercar.h"

ACountyHypercar::ACountyHypercar()
{
	ConfigureHypercarSpec();
}

void ACountyHypercar::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureHypercarSpec();
}

void ACountyHypercar::ConfigureHypercarSpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.hypercar");
		VehicleSpec.DisplayName = TEXT("County Velocity");
		VehicleSpec.Manufacturer = TEXT("County Motors - Hypercar Division");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::HighPerformanceSports;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Gasoline;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::AWD; // Quad motor or advanced AWD
		VehicleSpec.ChassisHint = TEXT("SportsCar");

		// Dimensions - Low, wide hypercar ~4.5m
		VehicleSpec.Dimensions.LengthCm = 450.0f;
		VehicleSpec.Dimensions.WidthCm = 200.0f;
		VehicleSpec.Dimensions.HeightCm = 112.0f; // Extremely low
		VehicleSpec.Dimensions.WheelbaseCm = 265.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 168.0f;
		VehicleSpec.Dimensions.RearTrackCm = 172.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 8.0f; // Very low
		VehicleSpec.Dimensions.FrontOverhangCm = 85.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 100.0f;

		// Powertrain - 8.0L Quad-Turbo W16 or Hybrid V8 + 3 electric motors
		// 1500 HP combined output
		VehicleSpec.Powertrain.PeakHorsepower = 1500;
		VehicleSpec.Powertrain.PeakTorqueNm = 1600; // Insane torque
		VehicleSpec.Powertrain.PeakPowerRPM = 7000;
		VehicleSpec.Powertrain.PeakTorqueRPM = 2000; // Electric motors give instant torque
		VehicleSpec.Powertrain.RedlineRPM = 8500;
		VehicleSpec.Powertrain.FinalDriveRatio = 3.0f; // Tall for top speed
		VehicleSpec.Powertrain.ForwardGearCount = 7; // 7-speed DCT
		VehicleSpec.Powertrain.FirstGearRatio = 3.2f; // Short for launch
		VehicleSpec.Powertrain.UpshiftRPMFraction = 0.95f; // Shift at redline
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.55f;
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.08f; // Lightning fast DCT

		// Chassis - Carbon fiber monocoque, active aero
		VehicleSpec.Chassis.CurbWeightKg = 1650; // Light despite power
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 44; // Rear biased
		VehicleSpec.Chassis.FrontSpringRate = 85000; // Very stiff for aero
		VehicleSpec.Chassis.RearSpringRate = 95000;
		VehicleSpec.Chassis.FrontDamperRate = 8000; // Active suspension
		VehicleSpec.Chassis.RearDamperRate = 9000;
		VehicleSpec.Chassis.FrontRideHeightCm = 8.0f; // Variable ride height
		VehicleSpec.Chassis.RearRideHeightCm = 8.5f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 6.0f; // Minimal for aero
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 28.0f; // Limited at speed
		VehicleSpec.Chassis.SteeringRatio = 11.0f; // Quick ratio
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 8000; // Active anti-roll
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 8500;

		// Tires - Custom Michelin Pilot Sport Cup 2 R or bespoke
		// Front: 285/30 R20, Rear: 355/25 R21
		VehicleSpec.Tires.FrontTireRadiusCm = 32.5f;
		VehicleSpec.Tires.RearTireRadiusCm = 33.5f;
		VehicleSpec.Tires.FrontTireWidthCm = 28.5f;
		VehicleSpec.Tires.RearTireWidthCm = 35.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.3f; // Extreme grip
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.35f;

		// Fuel - 100L racing fuel / E85 compatible
		VehicleSpec.Fuel.TankCapacity = 100.0f;
		VehicleSpec.Fuel.CityConsumption = 35.0f; // Terrible in city
		VehicleSpec.Fuel.HighwayConsumption = 18.0f;
		VehicleSpec.Fuel.CombinedConsumption = 24.0f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 3.5f; // High idle for cooling

		// Performance - THE NUMBERS
		VehicleSpec.Performance.TopSpeedKmh = 415; // 258 MPH
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 2.3f; // 0-62 MPH
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 2.3f;
		VehicleSpec.Performance.BrakingDistance100To0M = 29; // Carbon ceramic
		VehicleSpec.Performance.LateralAccelerationG = 1.35f; // With active aero

		// Economy - Ultra-exclusive
		VehicleSpec.Economy.BasePriceCents = 250000000; // $2.5 MILLION
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 1500000; // $15k/year
		VehicleSpec.Economy.AnnualInsuranceCostCents = 500000; // $5k/year
		VehicleSpec.Economy.DepreciationRatePerYear = 0.05f; // Appreciates!
		VehicleSpec.Economy.PassengerCapacity = 2;
		VehicleSpec.Economy.CargoCapacityLiters = 150; // Minimal
		VehicleSpec.Economy.MaxPayloadKg = 200;
		VehicleSpec.Economy.TowingCapacityKg = 0;
		VehicleSpec.Economy.CustomerDemandMultiplier = 0.01f; // Ultra-rare
		VehicleSpec.Economy.WarrantyBaseCostCents = 5000000; // $50k warranty
		VehicleSpec.Economy.WarrantyDurationYears = 2;
		VehicleSpec.Economy.WarrantyMileageLimitKm = 20000;

		// Cockpit - Race car ergonomics
		VehicleSpec.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(5.0f, -25.0f, 38.0f));
		VehicleSpec.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(5.0f, -190.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(5.0f, 190.0f, 0.0f)) };
		VehicleSpec.PelvisContact = FVector(0.0f, 0.0f, 15.0f); // Very low seating
		VehicleSpec.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(48.0f, -25.0f, 95.0f));
		VehicleSpec.SteeringWheelOutsideDiameterCm = 26.0f; // F1-style rectangular
		VehicleSpec.LeftPedalContact = FVector(68.0f, -40.0f, 40.0f);
		VehicleSpec.RightPedalContact = FVector(68.0f, -15.0f, 40.0f);
		VehicleSpec.LeftKneePole = FVector(25.0f, -25.0f, 65.0f);
		VehicleSpec.RightKneePole = FVector(45.0f, -3.0f, 65.0f);
		VehicleSpec.LeftElbowPole = FVector(10.0f, -55.0f, 85.0f);
		VehicleSpec.RightElbowPole = FVector(10.0f, 3.0f, 85.0f);
		VehicleSpec.LeftHandContact = FVector(-2.0f, -9.5f, 5.5f);
		VehicleSpec.RightHandContact = FVector(-2.0f, 9.5f, 5.5f);
		VehicleSpec.FootwellMinimum = FVector(28.0f, -60.0f, 15.0f);
		VehicleSpec.FootwellMaximum = FVector(125.0f, 12.0f, 110.0f);
		VehicleSpec.DriverLegsMinimum = FVector(-20.0f, -70.0f, 15.0f);
		VehicleSpec.DriverLegsMaximum = FVector(135.0f, 18.0f, 135.0f);
		VehicleSpec.CabinMinimum = FVector(-35.0f, -100.0f, 15.0f);
		VehicleSpec.CabinMaximum = FVector(150.0f, 30.0f, 140.0f);

		// Cameras - Low, wide FOV
		VehicleSpec.CockpitCameraLocation = FVector(18.0f, -25.0f, 115.0f);
		VehicleSpec.CockpitCameraRotation = FRotator(-25.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraLocation = FVector(0.0f, 0.0f, 100.0f);
		VehicleSpec.ChaseCameraRotation = FRotator(-18.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraArmLength = 400.0f; // Tight chase
		VehicleSpec.ChaseCameraSocketOffsetZ = 60.0f;

		ApplyVehicleSpec();
	}
}
