// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

using UnrealBuildTool;
using System.IO;

public class TP_VehicleAdv : ModuleRules
{
	public TP_VehicleAdv(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"AIModule",
			"CountySimCore",
			"CountySimUI",
			"CountyGameplayContracts",
			"CoreUObject",
			"Engine",
			"AnimationCore",
			"InputCore",
			"EnhancedInput",
			"ChaosVehicles",
			"ChaosVehiclesCore",
			"PhysicsCore",
			"TP_ThirdPerson",
			"UMG"
		});

		PublicIncludePaths.AddRange(new string[] {
			"TP_VehicleAdv",
			"TP_VehicleAdv/Tutorial",
			"TP_VehicleAdv/SportsCar",
			"TP_VehicleAdv/OffroadCar",
			"TP_VehicleAdv/Variant_OffRoad",
			"TP_VehicleAdv/Variant_TimeTrial",
			"TP_VehicleAdv/Variant_TimeTrial/UI"
		});
		
		// Add ChaosVehicles plugin public include path
		PublicIncludePaths.Add("C:/Program Files/Epic Games/UE_5.9/Engine/Plugins/Experimental/ChaosVehiclesPlugin/Source/ChaosVehicles/Public");

		PrivateDependencyModuleNames.AddRange(new string[] { });

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd" });
		}

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
