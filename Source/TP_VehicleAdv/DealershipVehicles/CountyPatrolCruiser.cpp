// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyPatrolCruiser.h"

ACountyPatrolCruiser::ACountyPatrolCruiser()
{
	ConfigureCruiserSpec();
}

void ACountyPatrolCruiser::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigureCruiserSpec();
}

void ACountyPatrolCruiser::ConfigureCruiserSpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.patrol_cruiser");
		VehicleSpec.DisplayName = TEXT("County Interceptor");
		VehicleSpec.Manufacturer = TEXT("County Motors - Special Vehicles Division");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::PatrolCruiser;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Gasoline;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::AWD;
		VehicleSpec.ChassisHint = TEXT("Sedan");

		// Dimensions - Based on full-size sedan, reinforced
		VehicleSpec.Dimensions.LengthCm = 505.0f;
		VehicleSpec.Dimensions.WidthCm = 190.0f;
		VehicleSpec.Dimensions.HeightCm = 148.0f;
		VehicleSpec.Dimensions.WheelbaseCm = 300.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 162.0f;
		VehicleSpec.Dimensions.RearTrackCm = 161.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 14.5f;
		VehicleSpec.Dimensions.FrontOverhangCm = 105.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 100.0f;

		// Powertrain - 3.5L Twin-Turbo V6 Police-tuned
		VehicleSpec.Powertrain.PeakHorsepower = 420;
		VehicleSpec.Powertrain.PeakTorqueNm = 600;
		VehicleSpec.Powertrain.PeakPowerRPM = 5800;
		VehicleSpec.Powertrain.PeakTorqueRPM = 2000;
		VehicleSpec.Powertrain.RedlineRPM = 6500;
		VehicleSpec.Powertrain.FinalDriveRatio = 3.15f;
		VehicleSpec.Powertrain.ForwardGearCount = 10;
		VehicleSpec.Powertrain.FirstGearRatio = 4.7f;
		VehicleSpec.Powertrain.UpshiftRPMFraction = 0.90f;
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.45f;
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.18f;

		// Chassis - Heavy duty, reinforced
		VehicleSpec.Chassis.CurbWeightKg = 2000;
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 53;
		VehicleSpec.Chassis.FrontSpringRate = 38000;
		VehicleSpec.Chassis.RearSpringRate = 36000;
		VehicleSpec.Chassis.FrontDamperRate = 4500;
		VehicleSpec.Chassis.RearDamperRate = 4200;
		VehicleSpec.Chassis.FrontRideHeightCm = 14.5f;
		VehicleSpec.Chassis.RearRideHeightCm = 14.5f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 10.0f;
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 33.0f;
		VehicleSpec.Chassis.SteeringRatio = 14.0f;
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 3500;
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 3200;

		// Tires - 245/45 R19 Pursuit-rated
		VehicleSpec.Tires.FrontTireRadiusCm = 34.0f;
		VehicleSpec.Tires.RearTireRadiusCm = 34.0f;
		VehicleSpec.Tires.FrontTireWidthCm = 24.5f;
		VehicleSpec.Tires.RearTireWidthCm = 24.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.15f;
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.15f;

		// Fuel - 75L
		VehicleSpec.Fuel.TankCapacity = 75.0f;
		VehicleSpec.Fuel.CityConsumption = 14.5f;
		VehicleSpec.Fuel.HighwayConsumption = 9.2f;
		VehicleSpec.Fuel.CombinedConsumption = 11.2f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 1.2f; // High idle for electronics

		// Performance
		VehicleSpec.Performance.TopSpeedKmh = 260;
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 4.7f;
		VehicleSpec.Performance.BrakingDistance100To0M = 32;
		VehicleSpec.Performance.LateralAccelerationG = 0.95f;

		// Economy - Agency only, not for public sale
		VehicleSpec.Economy.BasePriceCents = 5500000; // $55,000 (agency price)
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 200000;
		VehicleSpec.Economy.AnnualInsuranceCostCents = 300000;
		VehicleSpec.Economy.DepreciationRatePerYear = 0.25f;
		VehicleSpec.Economy.PassengerCapacity = 5; // Includes prisoner partition
		VehicleSpec.Economy.CargoCapacityLiters = 400; // Reduced by equipment
		VehicleSpec.Economy.MaxPayloadKg = 500;
		VehicleSpec.Economy.TowingCapacityKg = 0;
		VehicleSpec.Economy.CustomerDemandMultiplier = 0.0f; // Agency only
		VehicleSpec.Economy.WarrantyBaseCostCents = 500000; // Extended agency warranty
		VehicleSpec.Economy.WarrantyDurationYears = 5;
		VehicleSpec.Economy.WarrantyMileageLimitKm = 150000;

		// Cockpit - Police equipment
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
