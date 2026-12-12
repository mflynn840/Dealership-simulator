// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "County/CountyStarterCarPawn.h"

#include "TP_VehicleAdv/Components/VehicleSeatComponent.h"

ACountyStarterCarPawn::ACountyStarterCarPawn()
{
	if (UVehicleSeatComponent* Seat = GetDriverSeat())
	{
		Seat->DriverSeatRelativeTransform = FTransform(FRotator::ZeroRotator, FVector(10.0f, -30.0f, 60.0f));
		Seat->LeftFootPedalTargetVehicleLocal = FVector(80.0f, -62.0f, 70.0f);
		Seat->RightFootPedalTargetVehicleLocal = FVector(80.0f, -32.0f, 70.0f);
		Seat->FootWellMinimumVehicleLocal = FVector(45.0f, -100.0f, 60.0f);
		Seat->FootWellMaximumVehicleLocal = FVector(135.0f, 10.0f, 125.0f);
		Seat->DriverLegsMinimumVehicleLocal = FVector(-30.0f, -115.0f, 35.0f);
		Seat->DriverLegsMaximumVehicleLocal = FVector(155.0f, 30.0f, 155.0f);
		Seat->SeatedTorsoLeanDegrees = 28.0f;
	}

}
