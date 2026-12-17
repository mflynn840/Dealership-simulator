// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TP_VehicleAdvUI.generated.h"

/**
 *  Simple Vehicle HUD class
 *  Displays the current speed and gear.
 *  Widget setup is handled in a Blueprint subclass.
 */
UCLASS(abstract)
class UTP_VehicleAdvUI : public UUserWidget
{
	GENERATED_BODY()
	
protected:

	/** Controls the display of speed in km/h or mph. The County HUD Blueprint label is MPH. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Vehicle")
	bool bIsMPH = true;

public:
	/** Explicit unit choice used by the active project HUD. */
	void SetSpeedDisplayMPH(bool bInMPH) { bIsMPH = bInMPH; }
	bool IsSpeedDisplayMPH() const { return bIsMPH; }
	float ConvertSpeedToDisplayUnits(float SpeedCmPerSecond) const;

	/** Called to update the speed display */
	void UpdateSpeed(float NewSpeed);

	/** Called to update the gear display */
	void UpdateGear(int32 NewGear);

	/** Called to update the vehicle fuel level display */
	void UpdateFuel(float NormalizedFuel, float RemainingLiters, float CapacityLiters);

protected:

	/** Implemented in Blueprint to display the new speed */
	UFUNCTION(BlueprintImplementableEvent, Category="Vehicle")
	void OnSpeedUpdate(float NewSpeed);

	/** Implemented in Blueprint to display the new gear */
	UFUNCTION(BlueprintImplementableEvent, Category="Vehicle")
	void OnGearUpdate(int32 NewGear);

	/** Implemented in Blueprint to display vehicle fuel state */
	UFUNCTION(BlueprintImplementableEvent, Category="Vehicle")
	void OnFuelUpdate(float NormalizedFuel, float RemainingLiters, float CapacityLiters);
};
