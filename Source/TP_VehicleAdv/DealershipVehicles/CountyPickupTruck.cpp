// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "DealershipVehicles/CountyPickupTruck.h"

ACountyPickupTruck::ACountyPickupTruck()
{
	ConfigurePickupSpec();
}

void ACountyPickupTruck::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ConfigurePickupSpec();
}

void ACountyPickupTruck::ConfigurePickupSpec()
{
	if (VehicleSpec.VehicleId.IsEmpty())
	{
		VehicleSpec.VehicleId = TEXT("county.vehicle.pickup_truck");
		VehicleSpec.DisplayName = TEXT("County Workhorse");
		VehicleSpec.Manufacturer = TEXT("County Commercial Vehicles");
		VehicleSpec.ModelYear = TEXT("2025");
		VehicleSpec.VehicleClass = ECountyVehicleClass::PickupTruck;
		VehicleSpec.FuelType = ECountyVehicleFuelType::Gasoline;
		VehicleSpec.Drivetrain = ECountyVehicleDrivetrain::FourWD;
		VehicleSpec.ChassisHint = TEXT("Pickup");

		// Dimensions - Crew cab pickup ~5.3m
		VehicleSpec.Dimensions.LengthCm = 530.0f;
		VehicleSpec.Dimensions.WidthCm = 198.0f;
		VehicleSpec.Dimensions.HeightCm = 192.0f;
		VehicleSpec.Dimensions.WheelbaseCm = 325.0f;
		VehicleSpec.Dimensions.FrontTrackCm = 168.0f;
		VehicleSpec.Dimensions.RearTrackCm = 168.0f;
		VehicleSpec.Dimensions.GroundClearanceCm = 22.0f;
		VehicleSpec.Dimensions.FrontOverhangCm = 105.0f;
		VehicleSpec.Dimensions.RearOverhangCm = 100.0f;

		// Powertrain - 2.7L Twin-Turbo V6
		VehicleSpec.Powertrain.PeakHorsepower = 325;
		VehicleSpec.Powertrain.PeakTorqueNm = 550;
		VehicleSpec.Powertrain.PeakPowerRPM = 5500;
		VehicleSpec.Powertrain.PeakTorqueRPM = 2000;
		VehicleSpec.Powertrain.RedlineRPM = 6000;
		VehicleSpec.Powertrain.FinalDriveRatio = 3.73f;
		VehicleSpec.Powertrain.ForwardGearCount = 10;
		VehicleSpec.Powertrain.FirstGearRatio = 4.7f;
		VehicleSpec.Powertrain.UpshiftRPMFraction = 0.88f;
		VehicleSpec.Powertrain.DownshiftRPMFraction = 0.42f;
		VehicleSpec.Powertrain.GearChangeTimeSeconds = 0.25f;

		// Chassis - Body-on-frame, 4WD
		VehicleSpec.Chassis.CurbWeightKg = 2150;
		VehicleSpec.Chassis.FrontWeightDistributionPercent = 54;
		VehicleSpec.Chassis.FrontSpringRate = 38000;
		VehicleSpec.Chassis.RearSpringRate = 45000;
		VehicleSpec.Chassis.FrontDamperRate = 4000;
		VehicleSpec.Chassis.RearDamperRate = 4800;
		VehicleSpec.Chassis.FrontRideHeightCm = 22.0f;
		VehicleSpec.Chassis.RearRideHeightCm = 24.0f;
		VehicleSpec.Chassis.MaxSuspensionTravelCm = 15.0f;
		VehicleSpec.Chassis.MaxSteeringAngleDeg = 36.0f;
		VehicleSpec.Chassis.SteeringRatio = 17.0f;
		VehicleSpec.Chassis.FrontAntiRollBarStiffness = 2800;
		VehicleSpec.Chassis.RearAntiRollBarStiffness = 3000;

		// Tires - 265/70 R17 AT
		VehicleSpec.Tires.FrontTireRadiusCm = 38.5f;
		VehicleSpec.Tires.RearTireRadiusCm = 38.5f;
		VehicleSpec.Tires.FrontTireWidthCm = 26.5f;
		VehicleSpec.Tires.RearTireWidthCm = 26.5f;
		VehicleSpec.Tires.FrontTireFrictionMultiplier = 1.1f;
		VehicleSpec.Tires.RearTireFrictionMultiplier = 1.1f;

		// Fuel - 90L
		VehicleSpec.Fuel.TankCapacity = 90.0f;
		VehicleSpec.Fuel.CityConsumption = 13.5f;
		VehicleSpec.Fuel.HighwayConsumption = 10.2f;
		VehicleSpec.Fuel.CombinedConsumption = 11.5f;
		VehicleSpec.Fuel.IdleConsumptionPerHour = 1.2f;

		// Performance
		VehicleSpec.Performance.TopSpeedKmh = 180;
		VehicleSpec.Performance.ZeroTo100KmhSeconds = 6.2f;
		VehicleSpec.Performance.BrakingDistance100To0M = 38;
		VehicleSpec.Performance.LateralAccelerationG = 0.78f;

		// Economy
		VehicleSpec.Economy.BasePriceCents = 4200000; // $42,000
		VehicleSpec.Economy.AnnualMaintenanceCostCents = 95000;
		VehicleSpec.Economy.AnnualInsuranceCostCents = 140000;
		VehicleSpec.Economy.DepreciationRatePerYear = 0.14f;
		VehicleSpec.Economy.PassengerCapacity = 5;
		VehicleSpec.Economy.CargoCapacityLiters = 1800; // Bed volume
		VehicleSpec.Economy.MaxPayloadKg = 1000;
		VehicleSpec.Economy.TowingCapacityKg = 4500;
		VehicleSpec.Economy.CustomerDemandMultiplier = 1.1f;
		VehicleSpec.Economy.WarrantyBaseCostCents = 220000;
		VehicleSpec.Economy.WarrantyDurationYears = 3;
		VehicleSpec.Economy.WarrantyMileageLimitKm = 100000;

		// Cockpit - High seating position
		VehicleSpec.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(15.0f, -30.0f, 85.0f));
		VehicleSpec.DriverExitTransforms = {
			FTransform(FRotator::ZeroRotator, FVector(15.0f, -230.0f, 0.0f)),
			FTransform(FRotator(0.0f, 180.0f, 0.0f), FVector(15.0f, 230.0f, 0.0f)) };
		VehicleSpec.PelvisContact = FVector(0.0f, 0.0f, 24.0f);
		VehicleSpec.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(60.0f, -30.0f, 130.0f));
		VehicleSpec.SteeringWheelOutsideDiameterCm = 27.0f;
		VehicleSpec.LeftPedalContact = FVector(85.0f, -50.0f, 60.0f);
		VehicleSpec.RightPedalContact = FVector(80.0f, -22.0f, 60.0f);
		VehicleSpec.LeftKneePole = FVector(40.0f, -35.0f, 95.0f);
		VehicleSpec.RightKneePole = FVector(65.0f, -10.0f, 95.0f);
		VehicleSpec.LeftElbowPole = FVector(22.0f, -68.0f, 110.0f);
		VehicleSpec.RightElbowPole = FVector(22.0f, 8.0f, 110.0f);
		VehicleSpec.LeftHandContact = FVector(-2.0f, -11.0f, 6.5f);
		VehicleSpec.RightHandContact = FVector(-2.0f, 11.0f, 6.5f);
		VehicleSpec.FootwellMinimum = FVector(40.0f, -80.0f, 30.0f);
		VehicleSpec.FootwellMaximum = FVector(170.0f, 25.0f, 145.0f);
		VehicleSpec.DriverLegsMinimum = FVector(-35.0f, -90.0f, 30.0f);
		VehicleSpec.DriverLegsMaximum = FVector(180.0f, 30.0f, 180.0f);
		VehicleSpec.CabinMinimum = FVector(-50.0f, -130.0f, 30.0f);
		VehicleSpec.CabinMaximum = FVector(195.0f, 45.0f, 200.0f);

		// Cameras
		VehicleSpec.CockpitCameraLocation = FVector(30.0f, -30.0f, 165.0f);
		VehicleSpec.CockpitCameraRotation = FRotator(-15.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraLocation = FVector(0.0f, 0.0f, 170.0f);
		VehicleSpec.ChaseCameraRotation = FRotator(-8.0f, 0.0f, 0.0f);
		VehicleSpec.ChaseCameraArmLength = 620.0f;
		VehicleSpec.ChaseCameraSocketOffsetZ = 100.0f;

		ApplyVehicleSpec();
	}
}
