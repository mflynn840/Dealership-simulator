// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountyPatrolCruiser.generated.h"

/**
 * County Patrol Cruiser - Police interceptor
 * Fictional manufacturer: County Motors - Special Vehicles Division
 * Class: Patrol Cruiser (Agency only)
 */
UCLASS()
class TP_VEHICLEADV_API ACountyPatrolCruiser : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountyPatrolCruiser();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigureCruiserSpec();
};
