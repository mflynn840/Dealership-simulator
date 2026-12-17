// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountyLuxurySedan.generated.h"

/**
 * County Luxury Sedan - Premium executive sedan
 * Fictional manufacturer: County Motors - Prestige Division
 * Class: Luxury Sedan
 */
UCLASS()
class TP_VEHICLEADV_API ACountyLuxurySedan : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountyLuxurySedan();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigureLuxurySpec();
};
