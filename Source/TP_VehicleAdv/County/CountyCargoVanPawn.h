// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "TP_VehicleAdv/OffroadCar/TP_VehicleAdvOffroadCar.h"
#include "CountyCargoVanPawn.generated.h"

class UStaticMeshComponent;
class UStaticMesh;
class USceneComponent;
class UPointLightComponent;

/** Project-owned heavy-duty cargo van. Chaos movement uses the shared vehicle base; body and cabin are this model's own components. */
UCLASS()
class TP_VEHICLEADV_API ACountyCargoVanPawn : public ATP_VehicleAdvOffroadCar
{
	GENERATED_BODY()

public:
	ACountyCargoVanPawn();
	virtual void Tick(float DeltaSeconds) override;
	virtual void ApplyCockpitLayoutToVehicle() override;
	virtual USceneComponent* GetDriverSteeringWheelComponent() const override { return VanSteeringWheelPivot.Get(); }
	virtual FVector GetDriverSteeringWheelRotationAxisLocal() const override { return FVector::RightVector; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	void ApplyCargoVanCockpitProfile();

private:
	UPROPERTY(VisibleAnywhere, Category="Van|Model")
	TArray<TObjectPtr<UStaticMeshComponent>> VanVisualParts;

	UPROPERTY(VisibleAnywhere, Category="Van|Wheels")
	TArray<TObjectPtr<UStaticMeshComponent>> VanWheelVisuals;
	UPROPERTY(VisibleAnywhere, Category="Van|Interior")
	TObjectPtr<USceneComponent> VanSteeringWheelPivot;
	UPROPERTY(VisibleAnywhere, Category="Van|Interior")
	TObjectPtr<UStaticMeshComponent> VanSteeringWheelMesh;
	UPROPERTY(VisibleAnywhere, Category="Van|Interior")
	TObjectPtr<UPointLightComponent> DriverCabinFillLight;

	UStaticMeshComponent* AddVanMeshPart(FName ComponentName, UStaticMesh* StaticMesh, UMaterialInterface* Material, const FTransform& RelativeTransform = FTransform::Identity);
	void BuildVanVisual();
};
