// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyFamilySUV.h"

ACountyFamilySUV::ACountyFamilySUV()
{
	ConfigureSUVSpec();
}

void ACountyFamilySUV::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureSUVSpec();
}

void ACountyFamilySUV::ConfigureSUVSpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.family_suv");
		VehicleSpec.DisplayName = TEXT("County Explorer");
		VehicleSpec.Manufacturer = TEXT("County Motors");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::FamilySUV;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Gasoline;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::AWD;
		VehicleSpec.ChassisHint = TEXT("SUV");

		// Dimensions - Mid-size SUV ~4.6m
		VehicleSpec.Dimensions.LengthCm = 460.0f;
		VehicleSpec.Dimensions.WidthCm = 188.0f;
		VehicleSpec.Dimensions.HeightCm = 168.0f;
		VehicleSpec.Dimensions.WheelbaseCm = 275.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 162.0f;
		VehicleSpec.Dimensions.RearTrackCm = 161.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 19.0f;
		VehicleSpec.Dimensions.FrontOverhangCm = 92.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 93.0f;

		// Powertrain - 2.5L Turbo 4-cyl
		VehicleSpec.Powertrain.PeakHorsepower = 250;
		VehicleSpec.Powertrain.PeakTorqueNm = 420;
		VehicleSpec.Powertrain.PeakPowerRPM = 5500;
		VehicleSpec.Powertrain.PeakTorqueRPM = 2000;
		VehicleSpec.Powertrain.RedlineRPM = 6200;
		VehicleSpec.Powertrain.FinalDriveRatio = 3.55f;
		VehicleSpec.Powertrain.ForwardGearCount = 8;
		VehicleSpec.Powertrain.FirstGearRatio = 4.8f;
		VehicleSpec.Powertrain.UpshiftRPMFraction = 0.88f;
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.40f;
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.28f;

		// Chassis - Unibody SUV, AWD
		VehicleSpec.Chassis.CurbWeightKg = 1750;
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 55;
		VehicleSpec.Chassis.FrontSpringRate = 30000;
		VehicleSpec.Chassis.RearSpringRate = 32000;
		VehicleSpec.Chassis.FrontDamperRate = 3000;
		VehicleSpec.Chassis.RearDamperRate = 3200;
		VehicleSpec.Chassis.FrontRideHeightCm = 19.0f;
		VehicleSpec.Chassis.RearRideHeightCm = 20.0f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 12.0f;
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 34.0f;
		VehicleSpec.Chassis.SteeringRatio = 16.0f;
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 2800;
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 2500;

		// Tires - 235/60 R18
		VehicleSpec.Tires.FrontTireRadiusCm = 35.0f;
		VehicleSpec.Tires.RearTireRadiusCm = 35.0f;
		VehicleSpec.Tires.FrontTireWidthCm = 23.5f;
		VehicleSpec.Tires.RearTireWidthCm = 23.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.05f;
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.05f;

		// Fuel - 60L
		VehicleSpec.Fuel.TankCapacity = 60.0f;
		VehicleSpec.Fuel.CityConsumption = 10.5f;
		VehicleSpec.Fuel.HighwayConsumption = 7.5f;
		VehicleSpec.Fuel.CombinedConsumption = 8.8f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 0.9f;

		// Performance
		VehicleSpec.Performance.TopSpeedKmh = 210;
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 6.5f;
		VehicleSpec.Performance.BrakingDistance100To0M = 37;
		VehicleSpec.Performance.LateralAccelerationG = 0.85f;

		// Economy
		VehicleSpec.Economy.BasePriceCents = 3400000; // $34,000
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 80000;
		VehicleSpec.Economy.AnnualInsuranceCostCents = 120000;
		VehicleSpec.Economy.DepreciationRatePerYear = 0.16f;
		VehicleSpec.Economy.PassengerCapacity = 5;
		VehicleSpec.Economy.CargoCapacityLiters = 600; // With seats up
		VehicleSpec.Economy.MaxPayloadKg = 550;
		VehicleSpec.Economy.TowingCapacityKg = 1500;
		VehicleSpec.Economy.CustomerDemandMultiplier = 1.3f; // Very popular segment
		VehicleSpec.Economy.WarrantyBaseCostCents = 200000;
		VehicleSpec.Economy.WarrantyDurationYears = 4;
		VehicleSpec.Economy.WarrantyMileageLimitKm = 80000;

		// Cockpit - Higher seating
		VehicleSpec.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(12.0f, -30.0f, 72.0f));
		VehicleSpec.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(12.0f, -225.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(12.0f, 225.0f, 0.0f)) };
		VehicleSpec.PelvisContact = FVector(0.0f, 0.0f, 22.0f);
		VehicleSpec.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(58.0f, -30.0f, 122.0f));
		VehicleSpec.SteeringWheelOutsideDiameterCm = 26.5f;
		VehicleSpec.LeftPedalContact = FVector(82.0f, -48.0f, 55.0f);
		VehicleSpec.RightPedalContact = FVector(78.0f, -20.0f, 55.0f);
		VehicleSpec.LeftKneePole = FVector(38.0f, -32.0f, 90.0f);
		VehicleSpec.RightKneePole = FVector(62.0f, -8.0f, 90.0f);
		VehicleSpec.LeftElbowPole = FVector(22.0f, -65.0f, 105.0f);
		VehicleSpec.RightElbowPole = FVector(22.0f, 8.0f, 105.0f);
		VehicleSpec.LeftHandContact = FVector(-2.0f, -10.5f, 6.3f);
		VehicleSpec.RightHandContact = FVector(-2.0f, 10.5f, 6.3f);
		VehicleSpec.FootwellMinimum = FVector(35.0f, -75.0f, 28.0f);
		VehicleSpec.FootwellMaximum = FVector(160.0f, 20.0f, 135.0f);
		VehicleSpec.DriverLegsMinimum = FVector(-30.0f, -85.0f, 28.0f);
		VehicleSpec.DriverLegsMaximum = FVector(175.0f, 25.0f, 170.0f);
		VehicleSpec.CabinMinimum = FVector(-45.0f, -125.0f, 28.0f);
		VehicleSpec.CabinMaximum = FVector(185.0f, 40.0f, 180.0f);

		// Cameras
		VehicleSpec.CockpitCameraLocation = FVector(28.0f, -30.0f, 155.0f);
		VehicleSpec.CockpitCameraRotation = FRotator(-16.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraLocation = FVector(0.0f, 0.0f, 150.0f);
		VehicleSpec.ChaseCameraRotation = FRotator(-10.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraArmLength = 550.0f;
		VehicleSpec.ChaseCameraSocketOffsetZ = 90.0f;

		ApplyVehicleSpec();
	}
}
