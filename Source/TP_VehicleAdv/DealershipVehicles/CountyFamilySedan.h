// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountyFamilySedan.generated.h"

/**
 * County Family Sedan - Mid-size family sedan
 * Fictional manufacturer: County Motors
 * Class: Family Sedan
 */
UCLASS()
class TP_VEHICLEADV_API ACountyFamilySedan : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountyFamilySedan();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigureSedanSpec();
};
