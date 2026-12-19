[CmdletBinding()]
param(
	[ValidateSet("Development", "Shipping")]
	[string]$Configuration = "Shipping",
	[string]$EngineRoot = $env:UE_WINDOWS_ROOT,
	[string]$FabVehicleSourceProjectRoot = 'C:\EnterpriseCountyBuild',
	[string]$WorkspaceRoot = (Join-Path $env:LOCALAPPDATA "EnterpriseCounty\WindowsBuild\PackageStage"),
	[string]$ArchiveRoot = (Join-Path $env:LOCALAPPDATA "EnterpriseCounty\Builds\Windows"),
	[string]$EditorBuildCacheRoot,
	[switch]$StageOnly,
	[switch]$SkipBuildEditor,
	[switch]$Launch
)

$ErrorActionPreference = "Stop"
# Resolve-Path .Path includes a FileSystem provider prefix for WSL UNC paths,
# which Robocopy does not understand. ProviderPath keeps the plain UNC path.
# Normalize the parent path as well: Resolve-Path can preserve the literal
# "Scripts\.." segment, which makes Robocopy's absolute /XD paths fail to match.
$SourceRoot = [System.IO.Path]::GetFullPath(
	(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).ProviderPath
).TrimEnd([System.IO.Path]::DirectorySeparatorChar, [System.IO.Path]::AltDirectorySeparatorChar)
$ProjectName = "EnterpriseCounty"
$ProjectFileName = "$ProjectName.uproject"

if (-not $EngineRoot) {
	$StandardEngineRoot = "C:\Program Files\Epic Games\UE_5.9"
	if (Test-Path (Join-Path $StandardEngineRoot "Engine\Build\BatchFiles\RunUAT.bat")) {
		$EngineRoot = $StandardEngineRoot
	} else {
		$ManifestPath = "C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat"
		if (Test-Path $ManifestPath) {
			$Manifest = Get-Content $ManifestPath -Raw | ConvertFrom-Json
			$EngineInstall = $Manifest.InstallationList | Where-Object {
				$_.AppName -match "UE_5\.9|UnrealEngine-5\.9" -or $_.InstallLocation -match "UE_5\.9"
			} | Select-Object -First 1
			if ($EngineInstall) { $EngineRoot = $EngineInstall.InstallLocation }
		}
	}
}

if (-not $EngineRoot -or -not (Test-Path (Join-Path $EngineRoot "Engine\Build\BatchFiles\RunUAT.bat"))) {
	throw "Unreal Engine 5.9 was not found. Install it through Epic Games Launcher or pass -EngineRoot."
}

$RunUAT = Join-Path $EngineRoot "Engine\Build\BatchFiles\RunUAT.bat"
$ProjectRoot = Join-Path $WorkspaceRoot "Project"
$ProjectFile = Join-Path $ProjectRoot $ProjectFileName
$ArchiveDirectory = Join-Path $ArchiveRoot $Configuration

New-Item -ItemType Directory -Force -Path $ProjectRoot, $ArchiveDirectory | Out-Null

# UBT and the Windows filesystem perform much better against an NTFS working copy
# than a project mounted from the WSL UNC share. Keep source files and assets in sync.
$ExcludedDirectories = @(
	".git", "Binaries", "Intermediate", "Saved", "DerivedDataCache",
	"Artifacts", "build", "Docs", "Tests", "Scripts", ".github", ".vscode", "outside_resources",
	".venv", "node_modules", ".pytest_cache"
) | ForEach-Object { Join-Path $SourceRoot $_ }
$RobocopyArguments = @($SourceRoot, $ProjectRoot, "/MIR", "/R:2", "/W:1", "/COPY:DAT", "/DCOPY:DAT", "/NFL", "/NDL", "/NP", "/XD") + $ExcludedDirectories

# Keep Windows build and cook caches outside Robocopy's mirrored source tree.
# Otherwise /MIR sees WSL's excluded generated directories as destination-only
# and deletes them before every build.
$PreservedDirectoryNames = @("Binaries", "Intermediate", "Saved", "DerivedDataCache")
$PreservedDirectoryStash = Join-Path $WorkspaceRoot (".generated-cache-" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Force -Path $PreservedDirectoryStash | Out-Null
try {
	foreach ($DirectoryName in $PreservedDirectoryNames) {
		$ProjectDirectory = Join-Path $ProjectRoot $DirectoryName
		if (Test-Path $ProjectDirectory) {
			Move-Item -LiteralPath $ProjectDirectory -Destination (Join-Path $PreservedDirectoryStash $DirectoryName)
		}
	}

	& robocopy.exe @RobocopyArguments
	$RobocopyExitCode = $LASTEXITCODE
	if ($RobocopyExitCode -ge 8) {
		throw "Project staging failed (robocopy exit code $RobocopyExitCode)."
	}
} finally {
	foreach ($DirectoryName in $PreservedDirectoryNames) {
		$StashedDirectory = Join-Path $PreservedDirectoryStash $DirectoryName
		if (Test-Path $StashedDirectory) {
			Move-Item -LiteralPath $StashedDirectory -Destination (Join-Path $ProjectRoot $DirectoryName)
		}
	}
	Remove-Item -LiteralPath $PreservedDirectoryStash -Force -ErrorAction SilentlyContinue
}

if (-not (Test-Path $ProjectFile)) {
	throw "Project staging completed without $ProjectFile."
}

# Fab Standard License source assets stay out of public Git. The trusted local
# Windows release runner stages the user's licensed source into this disposable
# package workspace and cooks it into the game product.
$FabAssetStager = Join-Path $PSScriptRoot 'stage_local_fab_vehicle_assets.ps1'
if (-not (Test-Path -LiteralPath $FabAssetStager -PathType Leaf)) {
	throw "Fab vehicle staging script is missing: $FabAssetStager"
}
& $FabAssetStager -SourceProjectRoot $FabVehicleSourceProjectRoot -DestinationProjectRoot $ProjectRoot

if ($StageOnly) {
	Write-Host "Windows project synchronized and licensed Fab assets staged: $ProjectRoot"
	return
}

if ($SkipBuildEditor -and -not $EditorBuildCacheRoot) {
	$EditorBuildCacheRoot = Join-Path $env:LOCALAPPDATA "EnterpriseCounty\WindowsBuild\CurrentSource\Project"
}
if ($SkipBuildEditor) {
	$EditorReceiptName = "EnterpriseCountyEditor.target"
	$StagedEditorReceipt = Join-Path $ProjectRoot "Binaries\Win64\$EditorReceiptName"
	$CachedEditorReceipt = Join-Path $EditorBuildCacheRoot "Binaries\Win64\$EditorReceiptName"
	if (-not (Test-Path $StagedEditorReceipt)) {
		if (-not (Test-Path $CachedEditorReceipt)) {
			throw "-SkipBuildEditor requires $StagedEditorReceipt or a matching editor build under -EditorBuildCacheRoot."
		}

		$EditorReceipt = Get-Content -LiteralPath $CachedEditorReceipt -Raw | ConvertFrom-Json
		if ($EditorReceipt.Version.MajorVersion -ne 5 -or $EditorReceipt.Version.MinorVersion -ne 9) {
			throw "Editor build cache must use Unreal Engine 5.9: $CachedEditorReceipt"
		}
		$ProjectProductPrefix = '$(ProjectDir)/Binaries/Win64/'
		foreach ($BuildProduct in $EditorReceipt.BuildProducts) {
			if (-not $BuildProduct.Path.StartsWith($ProjectProductPrefix, [StringComparison]::OrdinalIgnoreCase)) {
				continue
			}
			$RelativeProductPath = $BuildProduct.Path.Substring($ProjectProductPrefix.Length).Replace('/', '\')
			$CachedProduct = Join-Path (Join-Path $EditorBuildCacheRoot "Binaries\Win64") $RelativeProductPath
			$StagedProduct = Join-Path (Join-Path $ProjectRoot "Binaries\Win64") $RelativeProductPath
			if (-not (Test-Path $CachedProduct)) {
				throw "Editor build cache is missing receipt product: $CachedProduct"
			}
			New-Item -ItemType Directory -Force -Path (Split-Path -Parent $StagedProduct) | Out-Null
			Copy-Item -LiteralPath $CachedProduct -Destination $StagedProduct -Force
		}
		Copy-Item -LiteralPath $CachedEditorReceipt -Destination $StagedEditorReceipt -Force
	}
}

Write-Host "Packaging $ProjectFile for Win64 $Configuration with $EngineRoot"
Write-Host "Staged project: $ProjectRoot"
Write-Host "Output archive: $ArchiveDirectory"

$BuildCookRunArguments = @(
	"BuildCookRun",
	"-project=$ProjectFile",
	"-target=$ProjectName",
	"-noP4",
	"-platform=Win64",
	"-clientconfig=$Configuration",
	"-build",
	"-cook",
	"-iterate",
	"-stage",
	"-pak",
	"-archive",
	"-archivedirectory=$ArchiveDirectory",
	"-unattended",
	"-utf8output"
)
if ($SkipBuildEditor) {
	$BuildCookRunArguments += "-skipbuildeditor"
}

Push-Location $EngineRoot
try {
	& $RunUAT @BuildCookRunArguments
	$BuildCookRunExitCode = $LASTEXITCODE
} finally {
	Pop-Location
}
if ($BuildCookRunExitCode -ne 0) {
	throw "BuildCookRun failed with exit code $BuildCookRunExitCode."
}

$GameExecutable = Get-ChildItem -Path $ArchiveDirectory -Filter "$ProjectName.exe" -File -Recurse | Select-Object -First 1
if (-not $GameExecutable) {
	throw "BuildCookRun returned success but did not produce $ProjectName.exe under $ArchiveDirectory."
}

Write-Host "Windows package ready: $($GameExecutable.FullName)"
if ($Launch) {
	Start-Process -FilePath $GameExecutable.FullName -WorkingDirectory $GameExecutable.DirectoryName
}
