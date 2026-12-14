// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "TP_VehicleAdvSportsCar.h"
#include "TP_VehicleAdvSportsWheelFront.h"
#include "TP_VehicleAdvSportsWheelRear.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"

ATP_VehicleAdvSportsCar::ATP_VehicleAdvSportsCar()
{
	// Note: for faster iteration times, the vehicle setup can be tweaked in the Blueprint instead

	// Set up the chassis
	GetChaosVehicleMovement()->ChassisHeight = 144.0f;
	GetChaosVehicleMovement()->DragCoefficient = 0.31f;

	// Set up the wheels
	GetChaosVehicleMovement()->bLegacyWheelFrictionPosition = true;
	GetChaosVehicleMovement()->WheelSetups.SetNum(4);

	GetChaosVehicleMovement()->WheelSetups[0].WheelClass = UTP_VehicleAdvSportsWheelFront::StaticClass();
	GetChaosVehicleMovement()->WheelSetups[0].BoneName = FName("Phys_Wheel_FL");
	GetChaosVehicleMovement()->WheelSetups[0].AdditionalOffset = FVector(0.0f, 0.0f, 0.0f);

	GetChaosVehicleMovement()->WheelSetups[1].WheelClass = UTP_VehicleAdvSportsWheelFront::StaticClass();
	GetChaosVehicleMovement()->WheelSetups[1].BoneName = FName("Phys_Wheel_FR");
	GetChaosVehicleMovement()->WheelSetups[1].AdditionalOffset = FVector(0.0f, 0.0f, 0.0f);

	GetChaosVehicleMovement()->WheelSetups[2].WheelClass = UTP_VehicleAdvSportsWheelRear::StaticClass();
	GetChaosVehicleMovement()->WheelSetups[2].BoneName = FName("Phys_Wheel_BL");
	GetChaosVehicleMovement()->WheelSetups[2].AdditionalOffset = FVector(0.0f, 0.0f, 0.0f);

	GetChaosVehicleMovement()->WheelSetups[3].WheelClass = UTP_VehicleAdvSportsWheelRear::StaticClass();
	GetChaosVehicleMovement()->WheelSetups[3].BoneName = FName("Phys_Wheel_BR");
	GetChaosVehicleMovement()->WheelSetups[3].AdditionalOffset = FVector(0.0f, 0.0f, 0.0f);

	// Set up the engine
	// NOTE: Check the Blueprint asset for the Torque Curve
	GetChaosVehicleMovement()->EngineSetup.MaxTorque = 750.0f;
	GetChaosVehicleMovement()->EngineSetup.MaxRPM = 7000.0f;
	GetChaosVehicleMovement()->EngineSetup.EngineIdleRPM = 900.0f;
	GetChaosVehicleMovement()->EngineSetup.EngineBrakeEffect = 0.2f;
	GetChaosVehicleMovement()->EngineSetup.EngineRevUpMOI = 5.0f;
	GetChaosVehicleMovement()->EngineSetup.EngineRevDownRate = 600.0f;

	// Set up the transmission
	// Set up the steering
	// NOTE: Check the Blueprint asset for the Steering Curve
	GetChaosVehicleMovement()->SteeringSetup.SteeringType = ESteeringType::Ackermann;
	GetChaosVehicleMovement()->SteeringSetup.AngleRatio = 0.7f;

	ApplySportsCarCockpitProfile();
}

void ATP_VehicleAdvSportsCar::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplySportsCarCockpitProfile();
}

void ATP_VehicleAdvSportsCar::ApplySportsCarCockpitProfile()
{
	if (UVehicleSeatComponent* Seat = GetDriverSeat())
	{
		// The low roof uses a lower seat datum and longer forward wheel reach. The
		// clearance envelope is model-specific; the character is never scaled down.
		Seat->CockpitLayout.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(-20.0f, -30.0f, 48.0f));
		Seat->CockpitLayout.PelvisContact = FVector(0.0f, 0.0f, 20.0f);
		Seat->CockpitLayout.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(24.0f, -30.0f, 100.0f));
		Seat->CockpitLayout.SteeringWheelOutsideDiameterCm = 26.0f;
		Seat->CockpitLayout.MinimumSteeringReachFraction = 0.62f;
		Seat->CockpitLayout.MaximumSteeringReachFraction = 0.94f;
		Seat->CockpitLayout.LeftPedalContact = FVector(55.0f, -50.0f, 38.0f);
		Seat->CockpitLayout.RightPedalContact = FVector(50.0f, -20.0f, 38.0f);
		Seat->CockpitLayout.LeftKneePole = FVector(20.0f, -38.0f, 68.0f);
		Seat->CockpitLayout.RightKneePole = FVector(26.0f, -5.0f, 68.0f);
		Seat->CockpitLayout.LeftElbowPole = FVector(7.0f, -75.0f, 105.0f);
		Seat->CockpitLayout.RightElbowPole = FVector(7.0f, 15.0f, 105.0f);
		Seat->CockpitLayout.FootwellMinimum = FVector(25.0f, -75.0f, 20.0f);
		Seat->CockpitLayout.FootwellMaximum = FVector(105.0f, 15.0f, 100.0f);
		Seat->CockpitLayout.DriverLegsMinimum = FVector(-45.0f, -85.0f, 20.0f);
		Seat->CockpitLayout.DriverLegsMaximum = FVector(125.0f, 25.0f, 145.0f);
		Seat->CockpitLayout.CabinMinimum = FVector(-70.0f, -130.0f, 15.0f);
		Seat->CockpitLayout.CabinMaximum = FVector(135.0f, 40.0f, 160.0f);
	}
	ApplyCockpitLayoutToVehicle();
}
