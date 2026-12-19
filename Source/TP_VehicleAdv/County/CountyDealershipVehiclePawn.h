// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "OffroadCar/TP_VehicleAdvOffroadCar.h"
#include "CountyDealershipVehiclePawn.generated.h"

class UStaticMeshComponent;
class UPoseableMeshComponent;

/**
 * Drivable Chaos vehicle spawned when buying an Enterprise Auto Dealership model
 * (sport cars, utility vans, pickups, SUV, delivery trucks and fleet contracts).
 */
UCLASS()
class TP_VEHICLEADV_API ACountyDealershipVehiclePawn : public ATP_VehicleAdvOffroadCar
{
	GENERATED_BODY()

public:
	ACountyDealershipVehiclePawn();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category="Dealership")
	void ConfigureModelVariant(
		const FString& InModelName,
		const FString& InChassisHint,
		const FLinearColor& InPaintColor,
		int32 InHorsepower);

	UPoseableMeshComponent* GetPoseableVehicleVisual() const { return PoseableVehicleVisual; }

protected:
	void RebuildBodyVisuals();
	void UpdatePoseableWheelVisuals();
	bool ApplyLicensedSkeletalVehicleBody();
	UStaticMeshComponent* AddLicensedVehicleVisualMesh(UStaticMesh* MeshAsset, FName AttachBone = NAME_None);
	UStaticMeshComponent* AddBodyBox(const FVector& RelLoc, const FVector& Scale, const FLinearColor& Color, UStaticMesh* OverrideMesh = nullptr, const FRotator& RelRot = FRotator::ZeroRotator);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> BodyParts;

	UPROPERTY(Transient)
	TObjectPtr<UPoseableMeshComponent> PoseableVehicleVisual;

	TMap<FName, FTransform> PoseableWheelReferenceTransforms;

	FString ModelName = TEXT("Civic Commuter Sedan");
	FString ChassisHint = TEXT("Sedan");
	FLinearColor PaintColor = FLinearColor(0.68f, 0.72f, 0.77f, 1.0f);
	int32 Horsepower = 220;
	bool bLicensedSkeletalVehicleBody = false;
};
