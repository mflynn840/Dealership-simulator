// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountyPickupTruck.generated.h"

/**
 * County Pickup Truck - Light duty pickup
 * Fictional manufacturer: County Commercial Vehicles
 * Class: Pickup Truck
 */
UCLASS()
class TP_VEHICLEADV_API ACountyPickupTruck : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountyPickupTruck();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigurePickupSpec();
};
