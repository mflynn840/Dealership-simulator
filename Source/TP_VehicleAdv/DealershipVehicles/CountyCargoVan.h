// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountyCargoVan.generated.h"

/**
 * County Cargo Van - Commercial cargo van
 * Fictional manufacturer: County Commercial Vehicles
 * Class: Cargo Van
 */
UCLASS()
class TP_VEHICLEADV_API ACountyCargoVan : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountyCargoVan();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigureVanSpec();
};
