// Copyright Epic Games, Inc. All Rights Reserved.

#include "CountyGameplayContracts/DealershipVehicleAssets.h"

namespace
{
	FSoftObjectPath AssetPath(const FString& PackagePath, const FString& AssetName)
	{
		FString NormalizedPackagePath = PackagePath;
		while (NormalizedPackagePath.EndsWith(TEXT("/")))
		{
			NormalizedPackagePath.LeftChopInline(1);
		}
		return FSoftObjectPath(NormalizedPackagePath + TEXT(".") + AssetName);
	}

	FSoftObjectPath ClassPath(const FString& PackagePath, const FString& AssetName)
	{
		FString NormalizedPackagePath = PackagePath;
		while (NormalizedPackagePath.EndsWith(TEXT("/")))
		{
			NormalizedPackagePath.LeftChopInline(1);
		}
		return FSoftObjectPath(NormalizedPackagePath + TEXT(".") + AssetName + TEXT("_C"));
	}

	FSoftObjectPath NativeVehicleWheelClass(const TCHAR* ClassName)
	{
		return FSoftObjectPath(FString(TEXT("/Script/TP_VehicleAdv.")) + ClassName);
	}

	FCountyDealershipWheelAssetDefinition MakeWheel(
		const TCHAR* PhysicsBone,
		const FSoftObjectPath& WheelClass,
		const TCHAR* VisualBone = TEXT(""),
		const TCHAR* VisualMeshPackage = TEXT(""),
		const TCHAR* VisualMeshAsset = TEXT(""))
	{
		FCountyDealershipWheelAssetDefinition Wheel;
		Wheel.PhysicsBone = FName(PhysicsBone);
		Wheel.WheelClass = WheelClass;
		Wheel.VisualBone = FName(VisualBone);
		if (VisualMeshPackage[0] != TEXT('\0'))
		{
			const FString VisualMeshAssetName(VisualMeshAsset);
			Wheel.VisualMesh = AssetPath(FString(VisualMeshPackage) + VisualMeshAssetName, VisualMeshAssetName);
		}
		return Wheel;
	}

	FCountyDealershipVehicleAssetDefinition MakeVehicleVarietyPack(
		const TCHAR* Hint,
		const TCHAR* MeshName,
		const TCHAR* WheelFolder,
		const ECountyVehicleDifferential Differential)
	{
		const FString Root(TEXT("/Game/VehicleVarietyPack"));
		const FString SkeletonFolder = Root + TEXT("/Skeletons/");
		FCountyDealershipVehicleAssetDefinition Vehicle;
		Vehicle.ChassisHint = FName(Hint);
		Vehicle.SkeletalMesh = AssetPath(SkeletonFolder + MeshName, MeshName);
		Vehicle.PhysicsAsset = AssetPath(SkeletonFolder + MeshName + TEXT("_PhysicsAsset"), MeshName + FString(TEXT("_PhysicsAsset")));
		// Vehicle Variety Pack's authored ABPs still inherit removed PhysXVehicles
		// classes, and the project's Chaos graph uses a different skeleton. Drive
		// the source wheel bones directly on a poseable visual at runtime instead.
		Vehicle.AnimationClass = FSoftObjectPath();
		const FString HintString(Hint);
		Vehicle.MassKg = (HintString == TEXT("FabBoxTruck") || HintString == TEXT("FabFlatbed")) ? 5400.0f : 1550.0f;
		Vehicle.Differential = Differential;
		Vehicle.bLegacyWheelFrictionPosition = false;
		Vehicle.bRenderSkeletalMesh = true;
		Vehicle.bUsePoseableSkeletalVisual = true;
		const FString FolderName(WheelFolder);
		const bool bUseOffroadSizedWheels = FolderName == TEXT("Pickup") || FolderName == TEXT("SUV") || FolderName == TEXT("BoxTruck");
		const FSoftObjectPath FrontWheelClass = NativeVehicleWheelClass(
			bUseOffroadSizedWheels ? TEXT("TP_VehicleAdvOffroadWheelFront") : TEXT("TP_VehicleAdvWheelFront"));
		const FSoftObjectPath RearWheelClass = NativeVehicleWheelClass(
			bUseOffroadSizedWheels ? TEXT("TP_VehicleAdvOffroadWheelRear") : TEXT("TP_VehicleAdvWheelRear"));
		Vehicle.Wheels = {
			MakeWheel(TEXT("Wheel_Front_Left"), FrontWheelClass, TEXT("Wheel_Front_Left")),
			MakeWheel(TEXT("Wheel_Front_Right"), FrontWheelClass, TEXT("Wheel_Front_Right")),
			MakeWheel(TEXT("Wheel_Rear_Left"), RearWheelClass, TEXT("Wheel_Rear_Left")),
			MakeWheel(TEXT("Wheel_Rear_Right"), RearWheelClass, TEXT("Wheel_Rear_Right"))
		};
		return Vehicle;
	}

	FCountyDealershipVehicleAssetDefinition MakeCitySample(
		const TCHAR* Hint,
		const TCHAR* Folder,
		const TCHAR* VehicleStem,
		const TCHAR* PhysicsAssetName,
		const TCHAR* FrontWheelClassName,
		const TCHAR* RearWheelClassName,
		const float MassKg,
		const ECountyVehicleDifferential Differential,
		const bool bHasThirdAxle = false)
	{
		const FString Root = FString(TEXT("/Game/CitySampleVehicles/")) + Folder;
		const FString MeshPackage = Root + TEXT("/Mesh/");
		const FString PhysicsPackage = Root + TEXT("/Physics/");
		const FString SkeletalName = FString(TEXT("SKM_")) + VehicleStem;
		const FString BodyName = FString(TEXT("SM_")) + VehicleStem + TEXT("_No_Wheel");
		const FString FrontWheelName(FrontWheelClassName);
		const FString RearWheelName(RearWheelClassName);
		// Truck and second-generation semi wheel classes still use the same
		// source wheel visual naming convention.
		const FString WheelVisualStem(VehicleStem);

		FCountyDealershipVehicleAssetDefinition Vehicle;
		Vehicle.ChassisHint = FName(Hint);
		Vehicle.SkeletalMesh = AssetPath(MeshPackage + SkeletalName, SkeletalName);
		Vehicle.PhysicsAsset = AssetPath(PhysicsPackage + PhysicsAssetName, PhysicsAssetName);
		Vehicle.AnimationClass = ClassPath(TEXT("/Game/CitySampleVehicles/Rig/ABP_Vehicle"), TEXT("ABP_Vehicle"));
		Vehicle.StaticBodyMesh = AssetPath(MeshPackage + BodyName, BodyName);
		Vehicle.MassKg = MassKg;
		Vehicle.Differential = Differential;
		Vehicle.bLegacyWheelFrictionPosition = true;
		Vehicle.bRenderSkeletalMesh = false;

		const FString FrontClassPackage = PhysicsPackage + FrontWheelName;
		const FString RearClassPackage = PhysicsPackage + RearWheelName;
		const FString FrontVisualL = FString(TEXT("SM_Wheel_Front_L_")) + WheelVisualStem;
		const FString FrontVisualR = FString(TEXT("SM_Wheel_Front_R_")) + WheelVisualStem;
		const FString RearVisualL = FString(TEXT("SM_Wheel_Rear_L_")) + WheelVisualStem;
		const FString RearVisualR = FString(TEXT("SM_Wheel_Rear_R_")) + WheelVisualStem;
		Vehicle.Wheels = {
			MakeWheel(TEXT("wheel_front_turn_l"), ClassPath(FrontClassPackage, FrontWheelName), TEXT("wheel_front_l"), *MeshPackage, *FrontVisualL),
			MakeWheel(TEXT("wheel_front_turn_r"), ClassPath(FrontClassPackage, FrontWheelName), TEXT("wheel_front_r"), *MeshPackage, *FrontVisualR),
			MakeWheel(TEXT("wheel_rear_l"), ClassPath(RearClassPackage, RearWheelName), TEXT("wheel_rear_l"), *MeshPackage, *RearVisualL),
			MakeWheel(TEXT("wheel_rear_r"), ClassPath(RearClassPackage, RearWheelName), TEXT("wheel_rear_r"), *MeshPackage, *RearVisualR)
		};
		if (bHasThirdAxle)
		{
			const FString ThirdL = FString(TEXT("SM_Wheel_Axel3_L_")) + WheelVisualStem;
			const FString ThirdR = FString(TEXT("SM_Wheel_Axel3_R_")) + WheelVisualStem;
			Vehicle.Wheels.Add(MakeWheel(TEXT("wheel_axel3_l"), ClassPath(RearClassPackage, RearWheelName), TEXT("wheel_axel3_l"), *MeshPackage, *ThirdL));
			Vehicle.Wheels.Add(MakeWheel(TEXT("wheel_axel3_r"), ClassPath(RearClassPackage, RearWheelName), TEXT("wheel_axel3_r"), *MeshPackage, *ThirdR));
		}

		return Vehicle;
	}
}

const TArray<FCountyDealershipVehicleAssetDefinition>& GetCountyDealershipVehicleAssetDefinitions()
{
	static const TArray<FCountyDealershipVehicleAssetDefinition> Definitions = []()
	{
		TArray<FCountyDealershipVehicleAssetDefinition> Result;
		Result.Reserve(17);
		Result.Add(MakeVehicleVarietyPack(TEXT("FabSportsCar"), TEXT("SK_SportsCar"), TEXT("SportsCar"), ECountyVehicleDifferential::RearWheelDrive));
		Result.Add(MakeVehicleVarietyPack(TEXT("FabHatchback"), TEXT("SK_Hatchback"), TEXT("Hatchback"), ECountyVehicleDifferential::FrontWheelDrive));
		Result.Add(MakeVehicleVarietyPack(TEXT("FabPickup"), TEXT("SK_Pickup"), TEXT("Pickup"), ECountyVehicleDifferential::AllWheelDrive));
		Result.Add(MakeVehicleVarietyPack(TEXT("FabSUV"), TEXT("SK_SUV"), TEXT("SUV"), ECountyVehicleDifferential::AllWheelDrive));
		Result.Add(MakeVehicleVarietyPack(TEXT("FabBoxTruck"), TEXT("SK_Truck_Box"), TEXT("BoxTruck"), ECountyVehicleDifferential::RearWheelDrive));
		Result.Add(MakeVehicleVarietyPack(TEXT("FabFlatbed"), TEXT("SK_Truck_Chassis"), TEXT("BoxTruck"), ECountyVehicleDifferential::RearWheelDrive));

		Result.Add(MakeCitySample(TEXT("CityVan01"), TEXT("vehicle01_Van"), TEXT("vehVan_vehicle01"), TEXT("PS_vehicle01_Van"), TEXT("CVW_Front_Wheel_vehVan_vehicle01"), TEXT("CVW_Rear_Wheel_vehVan_vehicle01"), 2100.0f, ECountyVehicleDifferential::FrontWheelDrive));
		Result.Add(MakeCitySample(TEXT("CitySport02"), TEXT("vehicle02_Car"), TEXT("vehCar_vehicle02"), TEXT("PS_vehicle02_Car"), TEXT("CVW_Front_Wheel_vehCar_vehicle02"), TEXT("CVW_Rear_Wheel_vehCar_vehicle02"), 1200.0f, ECountyVehicleDifferential::FrontWheelDrive));
		Result.Add(MakeCitySample(TEXT("CitySport03"), TEXT("vehicle03_Car"), TEXT("vehCar_vehicle03"), TEXT("PS_vehicle03_Car"), TEXT("CVW_Front_Wheel_vehCar_vehicle03"), TEXT("CVW_Rear_Wheel_vehCar_vehicle03"), 1850.0f, ECountyVehicleDifferential::RearWheelDrive));
		Result.Add(MakeCitySample(TEXT("CityTruck04"), TEXT("vehicle04_Truck"), TEXT("vehTruck_vehicle04"), TEXT("PS_vehicle04_Truck"), TEXT("CVW_vehTruck_vehicle04_Front_Wheel"), TEXT("CVW_vehTruck_vehicle04_Rear_Wheel"), 3130.0f, ECountyVehicleDifferential::RearWheelDrive));
		Result.Add(MakeCitySample(TEXT("CitySport05"), TEXT("vehicle05_Car"), TEXT("vehCar_vehicle05"), TEXT("PA_vehicle05_Car"), TEXT("CVW_Front_Wheel_vehCar_vehicle05"), TEXT("CVW_Rear_Wheel_vehCar_vehicle05"), 2300.0f, ECountyVehicleDifferential::RearWheelDrive));
		Result.Add(MakeCitySample(TEXT("CitySport06"), TEXT("vehicle06_Car"), TEXT("vehCar_vehicle06"), TEXT("PA_vehicle06_Car"), TEXT("CVW_Front_Wheel_vehCar_vehicle06"), TEXT("CVW_Rear_Wheel_vehCar_vehicle06"), 1750.0f, ECountyVehicleDifferential::AllWheelDrive));
		Result.Add(MakeCitySample(TEXT("CitySport07"), TEXT("vehicle07_Car"), TEXT("vehCar_vehicle07"), TEXT("PA_vehicle07_Car"), TEXT("CVW_Front_Wheel_vehCar_vehicle07"), TEXT("CVW_Rear_Wheel_vehCar_vehicle07"), 1400.0f, ECountyVehicleDifferential::FrontWheelDrive));
		Result.Add(MakeCitySample(TEXT("CitySemi08"), TEXT("vehicle08_Truck"), TEXT("vehTruck_vehicle08"), TEXT("PA_vehicle08_Truck"), TEXT("CVW_Front_Wheel_vehTruck_vehicle08_NEW"), TEXT("CVW_Rear_Wheel_vehTruck_vehicle08_NEW"), 9000.0f, ECountyVehicleDifferential::RearWheelDrive, true));
		Result.Add(MakeCitySample(TEXT("CityVan09"), TEXT("vehicle09_Van"), TEXT("vehVan_vehicle09"), TEXT("PA_vehicle09_Van"), TEXT("CVW_Front_Wheel_vehVan_vehicle09"), TEXT("CVW_Rear_Wheel_vehVan_vehicle09"), 6500.0f, ECountyVehicleDifferential::RearWheelDrive));
		Result.Add(MakeCitySample(TEXT("CityBus10"), TEXT("vehicle10_Bus"), TEXT("vehBus_vehicle10"), TEXT("PA_vehicle10_Bus"), TEXT("CVW_Front_Wheel_vehBus_vehicle10"), TEXT("CVW_Rear_Wheel_vehBus_vehicle10"), 15000.0f, ECountyVehicleDifferential::RearWheelDrive));
		Result.Add(MakeCitySample(TEXT("CityRefuse11"), TEXT("vehicle11_Truck"), TEXT("vehTruck_vehicle11"), TEXT("PA_vehicle11_Truck"), TEXT("CVW_Front_Wheel_vehTruck_vehicle11"), TEXT("CVW_Rear_Wheel_vehTruck_vehicle11"), 20000.0f, ECountyVehicleDifferential::RearWheelDrive, true));
		return Result;
	}();
	return Definitions;
}

const FCountyDealershipVehicleAssetDefinition* FindCountyDealershipVehicleAssetDefinition(const FName ChassisHint)
{
	return GetCountyDealershipVehicleAssetDefinitions().FindByPredicate(
		[ChassisHint](const FCountyDealershipVehicleAssetDefinition& Definition)
		{
			return Definition.ChassisHint == ChassisHint;
		});
}
