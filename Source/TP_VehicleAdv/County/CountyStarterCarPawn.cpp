// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "County/CountyStarterCarPawn.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"

ACountyStarterCarPawn::ACountyStarterCarPawn()
{
	if (UVehicleSeatComponent* Seat = GetDriverSeat())
	{
		// Quinn's skeletal mesh has a baked -90 degree forward-axis offset. Keep the
		// actor offset that makes the rendered mesh face the chassis +X axis.
		Seat->DriverSeatRelativeTransform = FTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(10.0f, -30.0f, 60.0f));
		Seat->PelvisReferenceVehicleLocal = FVector(10.0f, -30.0f, 82.0f);
		Seat->LeftFootPedalTargetVehicleLocal = FVector(80.0f, -62.0f, 68.0f);
		Seat->RightFootPedalTargetVehicleLocal = FVector(80.0f, -32.0f, 68.0f);
		Seat->LeftKneePoleVehicleLocal = FVector(75.0f, -65.0f, 100.0f);
		Seat->RightKneePoleVehicleLocal = FVector(75.0f, -30.0f, 100.0f);
		// Keep both elbows toward the dash so forearms reach forward to the rim
		// instead of folding across the driver's chest.
		Seat->LeftElbowPoleVehicleLocal = FVector(35.0f, -75.0f, 120.0f);
		Seat->RightElbowPoleVehicleLocal = FVector(35.0f, 15.0f, 120.0f);
		Seat->FootWellMinimumVehicleLocal = FVector(45.0f, -100.0f, 60.0f);
		Seat->FootWellMaximumVehicleLocal = FVector(135.0f, 10.0f, 125.0f);
		Seat->DriverLegsMinimumVehicleLocal = FVector(-30.0f, -115.0f, 35.0f);
		Seat->DriverLegsMaximumVehicleLocal = FVector(155.0f, 30.0f, 155.0f);
		Seat->CabinMinimumVehicleLocal = FVector(-45.0f, -125.0f, 25.0f);
		Seat->CabinMaximumVehicleLocal = FVector(180.0f, 40.0f, 175.0f);
	}
	// Move the smaller wheel forward of the driver's torso so the wheel rim
	// does not sit inside the chest while the hands reach for it.
	GetSteeringWheelVisual()->SetRelativeLocation(FVector(40.0f, -30.0f, 115.0f));
	// The buggy has an open cockpit. Put the first-person camera at the driver's
	// eye line behind the wheel so the rim, hands, and trail are all in view.
	GetFrontSpringArm()->SetRelativeLocation(FVector(0.0f, -30.0f, 155.0f));

}
