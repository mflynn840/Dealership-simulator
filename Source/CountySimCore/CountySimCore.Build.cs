using System.IO;
using UnrealBuildTool;

public class CountySimCore : ModuleRules
{
	public CountySimCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.Add("Core");
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public"));
	}
}
