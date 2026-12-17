// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountyHypercar.generated.h"

/**
 * County Hypercar - 1500HP, 250+ MPH hypercar
 * Fictional manufacturer: County Motors - Hypercar Division "County Velocity"
 * Class: Hypercar (Extremely limited production)
 */
UCLASS()
class TP_VEHICLEADV_API ACountyHypercar : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountyHypercar();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigureHypercarSpec();
};
