// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "County/CountyStarterCarPawn.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"

ACountyStarterCarPawn::ACountyStarterCarPawn()
{
	ApplyModelPhysicsProfile();
	ApplyErgonomicsProfile();
}

void ACountyStarterCarPawn::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyModelPhysicsProfile();
	// Existing Blueprint children serialize native component defaults. Reapply
	// the model's calibrated seat/camera profile after those defaults are loaded.
	ApplyErgonomicsProfile();
}

void ACountyStarterCarPawn::ApplyModelPhysicsProfile()
{
	if (UChaosWheeledVehicleMovementComponent* Movement = GetChaosVehicleMovement())
	{
		Movement->EngineSetup.MaxTorque = FMath::Clamp(EnginePeakTorqueNm, 300.0f, 1200.0f);
	}
}

void ACountyStarterCarPawn::ApplyErgonomicsProfile()
{
	if (UVehicleSeatComponent* Seat = GetDriverSeat())
	{
		// Quinn's skeletal asset faces along mesh-local +Y; its baked -90 degree mesh
		// offset converts that axis to the actor's +X forward direction. Keep the
		// seated actor aligned with the vehicle so the rendered body faces forward.
		Seat->CockpitLayout.DriverSeatTransform = FTransform(FRotator::ZeroRotator, FVector(10.0f, -30.0f, 60.0f));
		Seat->CockpitLayout.PelvisContact = FVector(10.0f, -30.0f, 82.0f);
		Seat->CockpitLayout.SteeringWheelTransform = FTransform(FRotator::ZeroRotator, FVector(40.0f, -30.0f, 115.0f));
		// Keep both feet on the vehicle center-side of the open cockpit rails.
		// The old left target sat 40 cm outboard of the pelvis and made the calf
		// visibly cross the buggy side panel. Lower the pedal plane into the cubby
		// and keep the two foot targets roughly shoulder-width apart.
		Seat->CockpitLayout.LeftPedalContact = FVector(80.0f, -50.0f, 42.0f);
		Seat->CockpitLayout.RightPedalContact = FVector(70.0f, -20.0f, 42.0f);
		// Per-model pole vectors keep the knees near seat height while shortening
		// hip-to-pedal reach enough for a visibly bent driving posture.
		Seat->CockpitLayout.LeftKneePole = FVector(35.0f, -35.0f, 75.0f);
		Seat->CockpitLayout.RightKneePole = FVector(65.0f, -5.0f, 75.0f);
		// Keep both elbows toward the dash so forearms reach forward to the rim
		// instead of folding across the driver's chest.
		Seat->CockpitLayout.LeftElbowPole = FVector(35.0f, -75.0f, 120.0f);
		Seat->CockpitLayout.RightElbowPole = FVector(35.0f, 15.0f, 120.0f);
		Seat->CockpitLayout.FootwellMinimum = FVector(45.0f, -65.0f, 35.0f);
		Seat->CockpitLayout.FootwellMaximum = FVector(135.0f, 5.0f, 105.0f);
		Seat->CockpitLayout.DriverLegsMinimum = FVector(-30.0f, -75.0f, 30.0f);
		Seat->CockpitLayout.DriverLegsMaximum = FVector(155.0f, 15.0f, 155.0f);
		Seat->CockpitLayout.CabinMinimum = FVector(-45.0f, -125.0f, 25.0f);
		Seat->CockpitLayout.CabinMaximum = FVector(180.0f, 40.0f, 175.0f);
	}
	// Keep the cockpit camera near the driver's eye line, just behind and above
	// the calibrated wheel. These model-space values are covered by automation.
	GetFrontSpringArm()->SetRelativeLocation(FVector(25.0f, -30.0f, 145.0f));
	GetFrontSpringArm()->SetRelativeRotation(FRotator(-18.0f, 0.0f, 0.0f));
}
