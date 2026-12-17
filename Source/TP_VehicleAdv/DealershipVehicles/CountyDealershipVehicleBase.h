// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "TP_VehicleAdv/TP_VehicleAdvPawn.h"
#include "CountyGameplayContracts/CountyVehicleInterfaces.h"
#include "DealershipVehicles/CountyVehicleSpec.h"
#include "CountyDealershipVehicleBase.generated.h"

class UStaticMeshComponent;
class UMaterialInterface;
class UCurveFloat;
class USkeletalMesh;
class UAnimSequence;
class UCountyCharacterAppearanceComponent;

/**
 * Base class for all dealership vehicles. Data-driven from FCountyVehicleSpecData.
 * Each specific vehicle model is a Blueprint child of this class with its spec configured.
 */
class UPointLightComponent;

UCLASS(Blueprintable, BlueprintType, Abstract)
class TP_VEHICLEADV_API ACountyDealershipVehicleBase : public ATP_VehicleAdvPawn
{
	GENERATED_BODY()

public:
	ACountyDealershipVehicleBase();

	/** Initialize this vehicle from a spec data asset. Called after construction. */
	UFUNCTION(BlueprintCallable, Category="Vehicle|Dealership")
	void InitializeFromSpec(const FCountyVehicleSpecData& InSpec);

	/** Apply the spec's visual and physics configuration. */
	UFUNCTION(BlueprintCallable, Category="Vehicle|Dealership")
	void ApplyVehicleSpec();

	/** Get the vehicle's spec data. */
	UFUNCTION(BlueprintPure, Category="Vehicle|Dealership")
	const FCountyVehicleSpecData& GetVehicleSpec() const { return VehicleSpec; }

	/** Get the vehicle's runtime state for saving/loading. */
	UFUNCTION(BlueprintCallable, Category="Vehicle|Dealership")
	FCountyVehicleRuntimeState GetRuntimeState() const;

	/** Set the vehicle's runtime state (for loading). */
	UFUNCTION(BlueprintCallable, Category="Vehicle|Dealership")
	void SetRuntimeState(const FCountyVehicleRuntimeState& InState);

	/** Apply paint color to visual components. */
	UFUNCTION(BlueprintCallable, Category="Vehicle|Dealership")
	void SetPaintColor(const FLinearColor& InColor);

	/** Consume fuel based on distance driven. */
	UFUNCTION(BlueprintCallable, Category="Vehicle|Fuel")
	void ConsumeFuel(float DistanceKm, bool bIsCityDriving);

	/** Get current fuel level as 0-1 fraction. */
	UFUNCTION(BlueprintPure, Category="Vehicle|Fuel")
	float GetFuelLevel() const { return RuntimeState.FuelLevel; }

	/** Get current fuel in liters/kWh. */
	UFUNCTION(BlueprintPure, Category="Vehicle|Fuel")
	float GetFuelRemaining() const { return RuntimeState.FuelLevel * VehicleSpec.Fuel.TankCapacity; }

	/** Get range remaining in km. */
	UFUNCTION(BlueprintPure, Category="Vehicle|Fuel")
	float GetRangeRemainingKm() const;

	/** Refuel the vehicle. Returns actual amount added. */
	UFUNCTION(BlueprintCallable, Category="Vehicle|Fuel")
	float Refuel(float AmountLitersOrKwh);

	/** Add service record to history. */
	UFUNCTION(BlueprintCallable, Category="Vehicle|Maintenance")
	void AddServiceRecord(const FString& ServiceDescription);

	/** Get vehicle condition as 0-1 fraction. */
	UFUNCTION(BlueprintPure, Category="Vehicle|Maintenance")
	float GetConditionFraction() const { return RuntimeState.ConditionBps / 10000.0f; }

	/** Apply wear from driving. */
	UFUNCTION(BlueprintCallable, Category="Vehicle|Maintenance")
	void ApplyDrivingWear(float DistanceKm);

	/** Repair vehicle condition. */
	UFUNCTION(BlueprintCallable, Category="Vehicle|Maintenance")
	void RepairCondition(float AmountBps);

	/** Check if vehicle needs service. */
	UFUNCTION(BlueprintPure, Category="Vehicle|Maintenance")
	bool NeedsService() const;

	// Begin ICountyVehicleInterface overrides
	virtual FCountyVehicleCockpitLayout GetVehicleCockpitLayout_Implementation() const override;
	virtual USceneComponent* GetVehicleCockpitFrame_Implementation() const override;
	virtual USceneComponent* GetVehicleSteeringWheelFrame_Implementation() const override;
	virtual void ApplyCockpitLayoutToVehicle() override;
	virtual float RefuelVehicleLiters_Implementation(float AmountLiters) override;
	virtual float GetVehicleFuelFraction_Implementation() const override;
	virtual float GetVehicleFuelLiters_Implementation() const override;
	virtual float GetVehicleFuelCapacityLiters_Implementation() const override;
	virtual bool RepairVehicleCondition_Implementation(float AmountBps, const FString& ServiceDescription) override;
	// End ICountyVehicleInterface overrides

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	void BuildVisuals();
	void BuildInteriorVisuals();
	void SetupWheels();
	void SetupPhysicsFromSpec();
	void SetupEngineAndTransmissionFromSpec();
	void SetupSuspensionFromSpec();
	void SetupTiresFromSpec();
	void SetupSteeringWheel();
	void SetupCamerasFromSpec();
	void ApplyPaintToVisuals();

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category="Vehicle|Dealership")
	FCountyVehicleSpecData VehicleSpec;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle|Dealership", meta=(AllowPrivateAccess="true"))
	FCountyVehicleRuntimeState RuntimeState;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle|Visuals", meta=(AllowPrivateAccess="true"))
	TArray<TObjectPtr<UStaticMeshComponent>> BodyVisualParts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle|Visuals", meta=(AllowPrivateAccess="true"))
	TArray<TObjectPtr<UStaticMeshComponent>> InteriorVisualParts;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle|Visuals", meta=(AllowPrivateAccess="true"))
	TArray<TObjectPtr<UStaticMeshComponent>> WheelVisuals;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle|Visuals", meta=(AllowPrivateAccess="true"))
	TObjectPtr<USceneComponent> SteeringWheelPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle|Visuals", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> SteeringWheelMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle|Visuals", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UPointLightComponent> DriverCabinFillLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle|Visuals", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> DriverSeatMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Vehicle|Visuals", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> PassengerSeatMesh;

private:
	UStaticMeshComponent* AddBodyMeshPart(FName ComponentName, UStaticMesh* StaticMesh, UMaterialInterface* Material, const FTransform& RelativeTransform = FTransform::Identity);
	UStaticMeshComponent* AddWheelVisual(FName ComponentName, FName WheelBone, UStaticMesh* WheelMesh, UMaterialInterface* TireMaterial);
	void UpdateWheelVisuals(float DeltaTime);
	void UpdateSteeringWheelVisual(float DeltaTime);
	void UpdateFuelConsumption(float DeltaTime);
	void ApplyConditionEffects();
};
