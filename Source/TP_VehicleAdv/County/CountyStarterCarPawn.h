// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "TP_VehicleAdv/OffroadCar/TP_VehicleAdvOffroadCar.h"
#include "CountyStarterCarPawn.generated.h"

/** Project-owned buggy tuning, built on the shared Chaos vehicle. */
UCLASS()
class TP_VEHICLEADV_API ACountyStarterCarPawn : public ATP_VehicleAdvOffroadCar
{
	GENERATED_BODY()

public:
	ACountyStarterCarPawn();

	/** Per-model engine peak torque used by the shared Chaos transmission profile, in Nm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Vehicle|Powertrain", meta=(ClampMin="300.0", ClampMax="1200.0"))
	float EnginePeakTorqueNm = 670.0f;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	void ApplyModelPhysicsProfile();
	void ApplyErgonomicsProfile();
};
