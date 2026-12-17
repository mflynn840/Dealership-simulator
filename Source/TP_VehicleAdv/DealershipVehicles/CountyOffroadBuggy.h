// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountyOffroadBuggy.generated.h"

/**
 * County Offroad Buggy - Recreational off-roader
 * Fictional manufacturer: County Motors - Adventure Division
 * Class: Offroad Buggy
 */
UCLASS()
class TP_VEHICLEADV_API ACountyOffroadBuggy : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountyOffroadBuggy();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigureBuggySpec();
};
