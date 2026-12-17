// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "TP_VehicleAdvUI.h"

void UTP_VehicleAdvUI::UpdateSpeed(float NewSpeed)
{
	// call the Blueprint handler
	OnSpeedUpdate(ConvertSpeedToDisplayUnits(NewSpeed));
}

float UTP_VehicleAdvUI::ConvertSpeedToDisplayUnits(const float SpeedCmPerSecond) const
{
	return FMath::Abs(SpeedCmPerSecond) * (bIsMPH ? 0.0223694f : 0.036f);
}

void UTP_VehicleAdvUI::UpdateGear(int32 NewGear)
{
	// call the Blueprint handler
	OnGearUpdate(NewGear);
}

void UTP_VehicleAdvUI::UpdateFuel(const float NormalizedFuel, const float RemainingLiters, const float CapacityLiters)
{
	OnFuelUpdate(NormalizedFuel, RemainingLiters, CapacityLiters);
}
