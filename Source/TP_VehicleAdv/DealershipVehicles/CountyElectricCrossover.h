// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountyElectricCrossover.generated.h"

/**
 * County Electric Crossover - Compact electric SUV
 * Fictional manufacturer: County Motors - Electric Division
 * Class: Electric Crossover
 */
UCLASS()
class TP_VEHICLEADV_API ACountyElectricCrossover : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountyElectricCrossover();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigureEVSpec();
};
