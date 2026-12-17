// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountyCompactHatchback.generated.h"

/**
 * County Compact - Economy hatchback
 * Fictional manufacturer: County Motors
 * Class: Compact Economy
 */
UCLASS()
class TP_VEHICLEADV_API ACountyCompactHatchback : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountyCompactHatchback();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigureCompactSpec();
};
