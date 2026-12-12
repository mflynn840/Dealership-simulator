// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "TP_VehicleAdv/OffroadCar/TP_VehicleAdvOffroadCar.h"
#include "CountyCargoVanPawn.generated.h"

class UStaticMeshComponent;

/** Project-owned heavy-duty cargo van. Chaos movement uses the shared vehicle base; body and cabin are this model's own components. */
UCLASS()
class TP_VEHICLEADV_API ACountyCargoVanPawn : public ATP_VehicleAdvOffroadCar
{
	GENERATED_BODY()

public:
	ACountyCargoVanPawn();
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Van|Model")
	TArray<TObjectPtr<UStaticMeshComponent>> VanVisualParts;

	UPROPERTY(VisibleAnywhere, Category="Van|Wheels")
	TArray<TObjectPtr<UStaticMeshComponent>> VanWheelVisuals;

	UStaticMeshComponent* AddVanBox(FName ComponentName, const FVector& Location, const FVector& SizeCm, UMaterialInterface* Material, const FRotator& Rotation = FRotator::ZeroRotator);
	void BuildVanVisual();
};
