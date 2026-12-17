// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyCargoVan.h"

ACountyCargoVan::ACountyCargoVan()
{
	ConfigureVanSpec();
}

void ACountyCargoVan::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureVanSpec();
}

void ACountyCargoVan::ConfigureVanSpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.cargo_van");
		VehicleSpec.DisplayName = TEXT("County Transporter");
		VehicleSpec.Manufacturer = TEXT("County Commercial Vehicles");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::CargoVan;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Diesel;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::FWD;
		VehicleSpec.ChassisHint = TEXT("CargoVan");

		// Dimensions - Large van ~5.5m length
		VehicleSpec.Dimensions.LengthCm = 550.0f;
		VehicleSpec.Dimensions.WidthCm = 205.0f;
		VehicleSpec.Dimensions.HeightCm = 255.0f;
		VehicleSpec.Dimensions.WheelbaseCm = 345.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 172.0f;
		VehicleSpec.Dimensions.RearTrackCm = 172.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 16.0f;
		VehicleSpec.Dimensions.FrontOverhangCm = 95.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 110.0f;

		// Powertrain - 2.0L Turbo Diesel
		VehicleSpec.Powertrain.PeakHorsepower = 150;
		VehicleSpec.Powertrain.PeakTorqueNm = 380;
		VehicleSpec.Powertrain.PeakPowerRPM = 3800;
		VehicleSpec.Powertrain.PeakTorqueRPM = 1750;
		VehicleSpec.Powertrain.RedlineRPM = 4500;
		VehicleSpec.Powertrain.FinalDriveRatio = 3.92f;
		VehicleSpec.Powertrain.ForwardGearCount = 6;
		VehicleSpec.Powertrain.FirstGearRatio = 4.2f;
		VehicleSpec.Powertrain.UpshiftRPMFraction = 0.80f;
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.38f;
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.35f;

		// Chassis - Heavy duty commercial
		VehicleSpec.Chassis.CurbWeightKg = 2300;
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 55;
		VehicleSpec.Chassis.FrontSpringRate = 35000;
		VehicleSpec.Chassis.RearSpringRate = 50000;
		VehicleSpec.Chassis.FrontDamperRate = 3500;
		VehicleSpec.Chassis.RearDamperRate = 5000;
		VehicleSpec.Chassis.FrontRideHeightCm = 16.0f;
		VehicleSpec.Chassis.RearRideHeightCm = 18.0f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 12.0f;
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 35.0f;
		VehicleSpec.Chassis.SteeringRatio = 18.0f;
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 2000;
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 3000;

		// Tires - 215/65 R16C (commercial)
		VehicleSpec.Tires.FrontTireRadiusCm = 33.5f;
		VehicleSpec.Tires.RearTireRadiusCm = 33.5f;
		VehicleSpec.Tires.FrontTireWidthCm = 21.5f;
		VehicleSpec.Tires.RearTireWidthCm = 21.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.0f;
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.0f;

		// Fuel - 70L diesel
		VehicleSpec.Fuel.TankCapacity = 70.0f;
		VehicleSpec.Fuel.CityConsumption = 9.5f; // L/100km diesel
		VehicleSpec.Fuel.HighwayConsumption = 7.2f;
		VehicleSpec.Fuel.CombinedConsumption = 8.1f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 0.9f;

		// Performance
		VehicleSpec.Performance.TopSpeedKmh = 160;
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 13.5f;
		VehicleSpec.Performance.BrakingDistance100To0M = 42;
		VehicleSpec.Performance.LateralAccelerationG = 0.72f;

		// Economy
		VehicleSpec.Economy.BasePriceCents = 3500000; // $35,000
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 85000;
		VehicleSpec.Economy.AnnualInsuranceCostCents = 120000;
		VehicleSpec.Economy.DepreciationRatePerYear = 0.18f;
		VehicleSpec.Economy.PassengerCapacity = 3; // Driver + 2 passengers
		VehicleSpec.Economy.CargoCapacityLiters = 12000;
		VehicleSpec.Economy.MaxPayloadKg = 1400;
		VehicleSpec.Economy.TowingCapacityKg = 2500;
		VehicleSpec.Economy.CustomerDemandMultiplier = 1.0f; // Strong commercial demand
		VehicleSpec.Economy.WarrantyBaseCostCents = 200000;
		VehicleSpec.Economy.WarrantyDurationYears = 3;
		VehicleSpec.Economy.WarrantyMileageLimitKm = 100000;

		// Cockpit - Van dimensions (high roof, forward cab)
		VehicleSpec.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(110.0f, -50.0f, 95.0f));
		VehicleSpec.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(110.0f, -250.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(110.0f, 250.0f, 0.0f)) };
		VehicleSpec.PelvisContact = FVector(0.0f, 0.0f, 22.0f);
		VehicleSpec.SteeringWheelTransform = FTransform(FRotator(0.0f, -90.0f, 0.0f), FVector(155.0f, -50.0f, 130.0f));
		VehicleSpec.SteeringWheelOutsideDiameterCm = 28.0f;
		VehicleSpec.LeftPedalContact = FVector(175.0f, -65.0f, 70.0f);
		VehicleSpec.RightPedalContact = FVector(170.0f, -40.0f, 70.0f);
		VehicleSpec.LeftKneePole = FVector(155.0f, -58.0f, 105.0f);
		VehicleSpec.RightKneePole = FVector(145.0f, -48.0f, 105.0f);
		VehicleSpec.LeftElbowPole = FVector(145.0f, -92.0f, 145.0f);
		VehicleSpec.RightElbowPole = FVector(145.0f, -22.0f, 145.0f);
		VehicleSpec.LeftHandContact = FVector(10.0f, -2.0f, 6.5f);
		VehicleSpec.RightHandContact = FVector(-10.0f, -2.0f, 6.5f);
		VehicleSpec.FootwellMinimum = FVector(85.0f, -130.0f, 45.0f);
		VehicleSpec.FootwellMaximum = FVector(260.0f, 25.0f, 155.0f);
		VehicleSpec.DriverLegsMinimum = FVector(60.0f, -140.0f, 40.0f);
		VehicleSpec.DriverLegsMaximum = FVector(290.0f, 35.0f, 210.0f);
		VehicleSpec.CabinMinimum = FVector(40.0f, -155.0f, 45.0f);
		VehicleSpec.CabinMaximum = FVector(310.0f, 50.0f, 275.0f);

		// Cameras
		VehicleSpec.CockpitCameraLocation = FVector(110.0f, -50.0f, 195.0f);
		VehicleSpec.CockpitCameraRotation = FRotator(-35.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraLocation = FVector(0.0f, 0.0f, 200.0f);
		VehicleSpec.ChaseCameraRotation = FRotator(-10.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraArmLength = 800.0f;
		VehicleSpec.ChaseCameraSocketOffsetZ = 120.0f;

		ApplyVehicleSpec();
	}
}
