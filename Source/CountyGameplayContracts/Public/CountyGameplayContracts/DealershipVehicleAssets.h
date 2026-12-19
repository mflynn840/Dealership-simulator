// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"

/** Drivetrain setting kept engine-agnostic so the shared catalog contract does not own Chaos. */
enum class ECountyVehicleDifferential : uint8
{
	FrontWheelDrive,
	RearWheelDrive,
	AllWheelDrive
};

/** One wheel's Chaos setup and optional static wheel visual attached to an animated bone. */
struct COUNTYGAMEPLAYCONTRACTS_API FCountyDealershipWheelAssetDefinition
{
	FName PhysicsBone;
	FSoftObjectPath WheelClass;
	FName VisualBone;
	FSoftObjectPath VisualMesh;
};

/** Local-only licensed asset configuration for a unique dealership body. */
struct COUNTYGAMEPLAYCONTRACTS_API FCountyDealershipVehicleAssetDefinition
{
	FName ChassisHint;
	FSoftObjectPath SkeletalMesh;
	FSoftObjectPath PhysicsAsset;
	FSoftObjectPath AnimationClass;
	FSoftObjectPath StaticBodyMesh;
	TArray<FCountyDealershipWheelAssetDefinition> Wheels;
	float MassKg = 1500.0f;
	ECountyVehicleDifferential Differential = ECountyVehicleDifferential::RearWheelDrive;
	bool bLegacyWheelFrictionPosition = false;
	bool bRenderSkeletalMesh = true;
	/** Use a poseable duplicate for display when the source animation blueprint is not UE 5 compatible. */
	bool bUsePoseableSkeletalVisual = false;
};

/** All distinct licensed Fab and Epic sample vehicle integrations used by the dealership. */
COUNTYGAMEPLAYCONTRACTS_API const TArray<FCountyDealershipVehicleAssetDefinition>& GetCountyDealershipVehicleAssetDefinitions();

COUNTYGAMEPLAYCONTRACTS_API const FCountyDealershipVehicleAssetDefinition* FindCountyDealershipVehicleAssetDefinition(FName ChassisHint);
