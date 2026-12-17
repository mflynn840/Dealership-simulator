// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountyFamilySUV.generated.h"

/**
 * County Family SUV - Mid-size family SUV
 * Fictional manufacturer: County Motors
 * Class: Family SUV
 */
UCLASS()
class TP_VEHICLEADV_API ACountyFamilySUV : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountyFamilySUV();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigureSUVSpec();
};
