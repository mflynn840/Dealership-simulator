// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "OffroadCar/TP_VehicleAdvOffroadCar.h"
#include "CountyDealershipVehiclePawn.generated.h"

class UStaticMeshComponent;

/**
 * Drivable Chaos vehicle spawned when buying any of the 10 Enterprise Auto Dealership models
 * (Sports Coupe, Track GT, Roadster, Civic Sedan, Rancher Pickup, Overland SUV, Interceptor Cruiser, Vans, Buggy).
 */
UCLASS()
class TP_VEHICLEADV_API ACountyDealershipVehiclePawn : public ATP_VehicleAdvOffroadCar
{
	GENERATED_BODY()

public:
	ACountyDealershipVehiclePawn();
	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintCallable, Category="Dealership")
	void ConfigureModelVariant(
		const FString& InModelName,
		const FString& InChassisHint,
		const FLinearColor& InPaintColor,
		int32 InHorsepower);

protected:
	void RebuildBodyVisuals();
	UStaticMeshComponent* AddBodyBox(const FVector& RelLoc, const FVector& Scale, const FLinearColor& Color, UStaticMesh* OverrideMesh = nullptr, const FRotator& RelRot = FRotator::ZeroRotator);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BodyParts;

	FString ModelName = TEXT("Civic Commuter Sedan");
	FString ChassisHint = TEXT("Sedan");
	FLinearColor PaintColor = FLinearColor(0.68f, 0.72f, 0.77f, 1.0f);
	int32 Horsepower = 220;
};
