[CmdletBinding()]
param(
	[ValidateSet("Development", "Shipping")]
	[string]$Configuration = "Shipping",
	[string]$EngineRoot = $env:UE_WINDOWS_ROOT,
	[string]$WorkspaceRoot = (Join-Path $env:LOCALAPPDATA "EnterpriseCounty\WindowsBuild\PackageStage"),
	[string]$ArchiveRoot = (Join-Path $env:LOCALAPPDATA "EnterpriseCounty\Builds\Windows"),
	[switch]$Launch
)

$ErrorActionPreference = "Stop"
# Resolve-Path .Path includes a FileSystem provider prefix for WSL UNC paths,
# which Robocopy does not understand. ProviderPath keeps the plain UNC path.
$SourceRoot = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot "..")).ProviderPath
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
	"Artifacts", "build", "Docs", "Tests", "Scripts", ".github", ".vscode"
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
