[CmdletBinding()]
param(
	[string]$RepositoryRoot = (Split-Path -Parent $PSScriptRoot),
	[string]$EngineRoot = $env:UE_WINDOWS_ROOT,
	[string]$FabSourceProjectRoot = 'C:\EnterpriseCountyBuild'
)

$ErrorActionPreference = 'Stop'

if (-not $EngineRoot) {
	$StandardEngineRoot = 'C:\Program Files\Epic Games\UE_5.9'
	if (Test-Path -LiteralPath (Join-Path $StandardEngineRoot 'Engine\Build\BatchFiles\RunUAT.bat')) {
		$EngineRoot = $StandardEngineRoot
	} else {
		$ManifestPath = 'C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat'
		if (Test-Path -LiteralPath $ManifestPath) {
			$Manifest = Get-Content -LiteralPath $ManifestPath -Raw | ConvertFrom-Json
			$EngineInstall = $Manifest.InstallationList | Where-Object {
				$_.AppName -match 'UE_5\.9|UnrealEngine-5\.9' -or $_.InstallLocation -match 'UE_5\.9'
			} | Select-Object -First 1
			if ($EngineInstall) { $EngineRoot = $EngineInstall.InstallLocation }
		}
	}
}

if (-not $EngineRoot -or -not (Test-Path -LiteralPath (Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'))) {
	throw 'Unreal Engine 5.9 is missing. Install UE 5.9 through Epic Games Launcher (sign in and accept the Epic terms), then rerun setup.sh.'
}

$VsWhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $VsWhere -PathType Leaf)) {
	throw 'Visual Studio C++ Build Tools are missing. Install a Visual Studio version supported by UE 5.9 with the Desktop development with C++ workload and a Windows SDK, then rerun setup.sh.'
}
$VisualStudioRoot = (& $VsWhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
if (-not $VisualStudioRoot) {
	throw 'Visual Studio is installed without its x64 C++ toolchain. Add the Desktop development with C++ workload and a Windows SDK, then rerun setup.sh.'
}
$Compiler = Get-ChildItem -LiteralPath (Join-Path $VisualStudioRoot 'VC\Tools\MSVC') -Filter cl.exe -Recurse -File -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $Compiler) {
	throw "The Visual Studio C++ compiler was not found under $VisualStudioRoot. Repair the Visual Studio C++ workload and rerun setup.sh."
}
$WindowsSdkRoot = 'C:\Program Files (x86)\Windows Kits\10\Include'
$WindowsSdkVersion = Get-ChildItem -LiteralPath $WindowsSdkRoot -Directory -ErrorAction SilentlyContinue |
	Where-Object { (Test-Path -LiteralPath (Join-Path $_.FullName 'um')) -and (Test-Path -LiteralPath (Join-Path $_.FullName 'shared')) } |
	Sort-Object { [version]$_.Name } -Descending |
	Select-Object -First 1
if (-not $WindowsSdkVersion) {
	throw 'A Windows 10/11 SDK is missing. Add a Windows SDK through Visual Studio Installer, then rerun setup.sh.'
}

$FabProject = Join-Path $FabSourceProjectRoot 'EnterpriseCounty.uproject'
if (-not (Test-Path -LiteralPath $FabProject -PathType Leaf)) {
	throw "Private licensed asset project is missing: $FabProject. Install the approved vehicle packs into this local project, then rerun setup.sh."
}

$AssetStager = Join-Path $RepositoryRoot 'Scripts\stage_local_fab_vehicle_assets.ps1'
if (-not (Test-Path -LiteralPath $AssetStager -PathType Leaf)) {
	throw "Asset validation script is missing: $AssetStager"
}
& $AssetStager -SourceProjectRoot $FabSourceProjectRoot -ValidateOnly

Write-Output (ConvertTo-Json -Compress -InputObject @{
	status = 'passed'
	unreal_engine_59 = $EngineRoot
	visual_studio = $VisualStudioRoot
	compiler = $Compiler.FullName
	windows_sdk = $WindowsSdkVersion.Name
	private_vehicle_asset_project = $FabProject
})
