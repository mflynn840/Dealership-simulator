// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyFamilySedan.h"

ACountyFamilySedan::ACountyFamilySedan()
{
	ConfigureSedanSpec();
}

void ACountyFamilySedan::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureSedanSpec();
}

void ACountyFamilySedan::ConfigureSedanSpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.family_sedan");
		VehicleSpec.DisplayName = TEXT("County Aura");
		VehicleSpec.Manufacturer = TEXT("County Motors");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::FamilySedan;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Gasoline;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::FWD;
		VehicleSpec.ChassisHint = TEXT("Sedan");

		// Dimensions - Mid-size sedan ~4.7m
		VehicleSpec.Dimensions.LengthCm = 470.0f;
		VehicleSpec.Dimensions.WidthCm = 183.0f;
		VehicleSpec.Dimensions.HeightCm = 145.0f;
		VehicleSpec.Dimensions.WheelbaseCm = 275.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 157.0f;
		VehicleSpec.Dimensions.RearTrackCm = 156.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 14.5f;
		VehicleSpec.Dimensions.FrontOverhangCm = 95.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 100.0f;

		// Powertrain - 2.0L turbo 4-cylinder
		VehicleSpec.Powertrain.PeakHorsepower = 220;
		VehicleSpec.Powertrain.PeakTorqueNm = 350;
		VehicleSpec.Powertrain.PeakPowerRPM = 5500;
		VehicleSpec.Powertrain.PeakTorqueRPM = 1800;
		VehicleSpec.Powertrain.RedlineRPM = 6200;
		VehicleSpec.Powertrain.FinalDriveRatio = 3.55f;
		VehicleSpec.Powertrain.ForwardGearCount = 8;
		VehicleSpec.Powertrain.FirstGearRatio = 4.7f;
		VehicleSpec.Powertrain.UpshiftRPMFraction = 0.88f;
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.42f;
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.28f;

		// Chassis
		VehicleSpec.Chassis.CurbWeightKg = 1550;
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 58;
		VehicleSpec.Chassis.FrontSpringRate = 28000;
		VehicleSpec.Chassis.RearSpringRate = 26000;
		VehicleSpec.Chassis.FrontDamperRate = 2500;
		VehicleSpec.Chassis.RearDamperRate = 2300;
		VehicleSpec.Chassis.FrontRideHeightCm = 13.5f;
		VehicleSpec.Chassis.RearRideHeightCm = 13.5f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 10.0f;
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 34.0f;
		VehicleSpec.Chassis.SteeringRatio = 16.0f;
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 2500;
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 2000;

		// Tires - 225/50 R17
		VehicleSpec.Tires.FrontTireRadiusCm = 32.5f;
		VehicleSpec.Tires.RearTireRadiusCm = 32.5f;
		VehicleSpec.Tires.FrontTireWidthCm = 22.5f;
		VehicleSpec.Tires.RearTireWidthCm = 22.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.05f;
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.05f;

		// Fuel - 55L
		VehicleSpec.Fuel.TankCapacity = 55.0f;
		VehicleSpec.Fuel.CityConsumption = 9.8f;
		VehicleSpec.Fuel.HighwayConsumption = 6.2f;
		VehicleSpec.Fuel.CombinedConsumption = 7.6f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 0.8f;

		// Performance
		VehicleSpec.Performance.TopSpeedKmh = 230;
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 6.8f;
		VehicleSpec.Performance.BrakingDistance100To0M = 36;
		VehicleSpec.Performance.LateralAccelerationG = 0.88f;

		// Economy
		VehicleSpec.Economy.BasePriceCents = 2850000; // $28,500
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 75000;
		VehicleSpec.Economy.AnnualInsuranceCostCents = 110000;
		VehicleSpec.Economy.DepreciationRatePerYear = 0.15f;
		VehicleSpec.Economy.PassengerCapacity = 5;
		VehicleSpec.Economy.CargoCapacityLiters = 480;
		VehicleSpec.Economy.MaxPayloadKg = 500;
		VehicleSpec.Economy.TowingCapacityKg = 1200;
		VehicleSpec.Economy.CustomerDemandMultiplier = 1.1f;
		VehicleSpec.Economy.WarrantyBaseCostCents = 180000;
		VehicleSpec.Economy.WarrantyDurationYears = 4;
		VehicleSpec.Economy.WarrantyMileageLimitKm = 80000;

		// Cockpit - Sedan dimensions
		VehicleSpec.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(12.0f, -30.0f, 58.0f));
		VehicleSpec.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(12.0f, -220.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(12.0f, 220.0f, 0.0f)) };
		VehicleSpec.PelvisContact = FVector(0.0f, 0.0f, 21.0f);
		VehicleSpec.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(58.0f, -30.0f, 115.0f));
		VehicleSpec.SteeringWheelOutsideDiameterCm = 26.0f;
		VehicleSpec.LeftPedalContact = FVector(82.0f, -48.0f, 50.0f);
		VehicleSpec.RightPedalContact = FVector(78.0f, -20.0f, 50.0f);
		VehicleSpec.LeftKneePole = FVector(35.0f, -32.0f, 85.0f);
		VehicleSpec.RightKneePole = FVector(60.0f, -8.0f, 85.0f);
		VehicleSpec.LeftElbowPole = FVector(20.0f, -65.0f, 100.0f);
		VehicleSpec.RightElbowPole = FVector(20.0f, 8.0f, 100.0f);
		VehicleSpec.LeftHandContact = FVector(-2.0f, -10.5f, 6.3f);
		VehicleSpec.RightHandContact = FVector(-2.0f, 10.5f, 6.3f);
		VehicleSpec.FootwellMinimum = FVector(35.0f, -75.0f, 25.0f);
		VehicleSpec.FootwellMaximum = FVector(155.0f, 20.0f, 130.0f);
		VehicleSpec.DriverLegsMinimum = FVector(-30.0f, -85.0f, 25.0f);
		VehicleSpec.DriverLegsMaximum = FVector(170.0f, 25.0f, 165.0f);
		VehicleSpec.CabinMinimum = FVector(-45.0f, -125.0f, 25.0f);
		VehicleSpec.CabinMaximum = FVector(180.0f, 40.0f, 175.0f);

		// Cameras
		VehicleSpec.CockpitCameraLocation = FVector(28.0f, -30.0f, 145.0f);
		VehicleSpec.CockpitCameraRotation = FRotator(-18.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraLocation = FVector(0.0f, 0.0f, 140.0f);
		VehicleSpec.ChaseCameraRotation = FRotator(-12.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraArmLength = 520.0f;
		VehicleSpec.ChaseCameraSocketOffsetZ = 85.0f;

		ApplyVehicleSpec();
	}
}
