// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "DealershipVehicles/CountyDealershipVehicleBase.h"
#include "CountySportsCoupe.generated.h"

/**
 * County Sports Coupe - Two-door performance coupe
 * Fictional manufacturer: County Motors - Performance Division
 * Class: Sports Coupe
 */
UCLASS()
class TP_VEHICLEADV_API ACountySportsCoupe : public ACountyDealershipVehicleBase
{
	GENERATED_BODY()

public:
	ACountySportsCoupe();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ConfigureSportsSpec();
};
