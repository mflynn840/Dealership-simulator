using System.IO;
using UnrealBuildTool;

public class CountySimCore : ModuleRules
{
	public CountySimCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// A007 dependency split: RapidJSON serves ContentRegistry JSON parsing
		// (A008); SQLiteCore provides the engine-bundled SQLite C library used
		// by SqliteWorldStore (DB-01). JsonWorldStore's nlohmann dependency is
		// resolved separately in CMakeLists.txt for the standalone test build.
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"RapidJSON",
			"SQLiteCore"
		});
		PublicIncludePaths.Add(Path.Combine(ModuleDirectory, "Public"));
	}
}