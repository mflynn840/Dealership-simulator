using UnrealBuildTool;

public class CountyGameplayContracts : ModuleRules
{
	public CountyGameplayContracts(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
		// CountySimCore is engine-independent C++; the contracts module bridges
		// its authoritative domain to reflected projections.
		PublicDependencyModuleNames.Add("CountySimCore");
	}
}
