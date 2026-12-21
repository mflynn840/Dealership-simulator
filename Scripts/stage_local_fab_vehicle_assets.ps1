[CmdletBinding()]
param(
	[Parameter(Mandatory = $true)] [string]$SourceProjectRoot,
	[string]$DestinationProjectRoot,
	[switch]$ValidateOnly
)

$ErrorActionPreference = 'Stop'
if (-not $ValidateOnly -and [string]::IsNullOrWhiteSpace($DestinationProjectRoot)) {
	throw 'DestinationProjectRoot is required unless -ValidateOnly is specified.'
}
$SourceContent = Join-Path $SourceProjectRoot 'Content\VehicleVarietyPack'
$DestinationContent = if ($DestinationProjectRoot) { Join-Path $DestinationProjectRoot 'Content\VehicleVarietyPack' } else { $null }
$RequiredSource = @(
	'Skeletons\SK_SportsCar.uasset',
	'Skeletons\SK_Hatchback.uasset',
	'Skeletons\SK_Pickup.uasset',
	'Skeletons\SK_SUV.uasset',
	'Skeletons\SK_Truck_Box.uasset',
	'Skeletons\SK_Truck_Chassis.uasset'
)
foreach ($RelativePath in $RequiredSource) {
	$SourceAsset = Join-Path $SourceContent $RelativePath
	if (-not (Test-Path -LiteralPath $SourceAsset -PathType Leaf)) {
		throw "Licensed Fab vehicle source is missing: $SourceAsset. Install Vehicle Variety Pack in the local UE project before packaging."
	}
}
$RequiredDisplayMeshes = @(
	'Meshes\SM_SportsCar.uasset',
	'Meshes\SM_Hatchback.uasset',
	'Meshes\SM_Pickup.uasset',
	'Meshes\SM_SUV.uasset',
	'Meshes\SM_Truck_Box.uasset'
)
foreach ($RelativePath in $RequiredDisplayMeshes) {
	$SourceAsset = Join-Path $SourceContent $RelativePath
	if (-not (Test-Path -LiteralPath $SourceAsset -PathType Leaf)) {
		throw "Licensed Fab showroom mesh is missing: $SourceAsset"
	}
}

# Epic's extracted City Sample vehicle bodies are licensed project content. Keep
# the imported source in this private Windows staging workspace; never mirror it
# into the public WSL/Git checkout.
$CitySourceContent = Join-Path $SourceProjectRoot 'Content\CitySampleVehicles'
$CityDestinationContent = if ($DestinationProjectRoot) { Join-Path $DestinationProjectRoot 'Content\CitySampleVehicles' } else { $null }
$CityVehicleFolders = @(
	'vehicle01_Van', 'vehicle02_Car', 'vehicle03_Car', 'vehicle04_Truck',
	'vehicle05_Car', 'vehicle06_Car', 'vehicle07_Car', 'vehicle08_Truck',
	'vehicle09_Van', 'vehicle10_Bus', 'vehicle11_Truck'
)
$CityVehicleDefinitions = @(
	@{ Folder = 'vehicle01_Van'; Stem = 'vehVan_vehicle01'; Physics = 'PS_vehicle01_Van'; Front = 'CVW_Front_Wheel_vehVan_vehicle01'; Rear = 'CVW_Rear_Wheel_vehVan_vehicle01'; ThirdAxle = $false },
	@{ Folder = 'vehicle02_Car'; Stem = 'vehCar_vehicle02'; Physics = 'PS_vehicle02_Car'; Front = 'CVW_Front_Wheel_vehCar_vehicle02'; Rear = 'CVW_Rear_Wheel_vehCar_vehicle02'; ThirdAxle = $false },
	@{ Folder = 'vehicle03_Car'; Stem = 'vehCar_vehicle03'; Physics = 'PS_vehicle03_Car'; Front = 'CVW_Front_Wheel_vehCar_vehicle03'; Rear = 'CVW_Rear_Wheel_vehCar_vehicle03'; ThirdAxle = $false },
	@{ Folder = 'vehicle04_Truck'; Stem = 'vehTruck_vehicle04'; Physics = 'PS_vehicle04_Truck'; Front = 'CVW_vehTruck_vehicle04_Front_Wheel'; Rear = 'CVW_vehTruck_vehicle04_Rear_Wheel'; ThirdAxle = $false },
	@{ Folder = 'vehicle05_Car'; Stem = 'vehCar_vehicle05'; Physics = 'PA_vehicle05_Car'; Front = 'CVW_Front_Wheel_vehCar_vehicle05'; Rear = 'CVW_Rear_Wheel_vehCar_vehicle05'; ThirdAxle = $false },
	@{ Folder = 'vehicle06_Car'; Stem = 'vehCar_vehicle06'; Physics = 'PA_vehicle06_Car'; Front = 'CVW_Front_Wheel_vehCar_vehicle06'; Rear = 'CVW_Rear_Wheel_vehCar_vehicle06'; ThirdAxle = $false },
	@{ Folder = 'vehicle07_Car'; Stem = 'vehCar_vehicle07'; Physics = 'PA_vehicle07_Car'; Front = 'CVW_Front_Wheel_vehCar_vehicle07'; Rear = 'CVW_Rear_Wheel_vehCar_vehicle07'; ThirdAxle = $false },
	@{ Folder = 'vehicle08_Truck'; Stem = 'vehTruck_vehicle08'; Physics = 'PA_vehicle08_Truck'; Front = 'CVW_Front_Wheel_vehTruck_vehicle08_NEW'; Rear = 'CVW_Rear_Wheel_vehTruck_vehicle08_NEW'; ThirdAxle = $true },
	@{ Folder = 'vehicle09_Van'; Stem = 'vehVan_vehicle09'; Physics = 'PA_vehicle09_Van'; Front = 'CVW_Front_Wheel_vehVan_vehicle09'; Rear = 'CVW_Rear_Wheel_vehVan_vehicle09'; ThirdAxle = $false },
	@{ Folder = 'vehicle10_Bus'; Stem = 'vehBus_vehicle10'; Physics = 'PA_vehicle10_Bus'; Front = 'CVW_Front_Wheel_vehBus_vehicle10'; Rear = 'CVW_Rear_Wheel_vehBus_vehicle10'; ThirdAxle = $false },
	@{ Folder = 'vehicle11_Truck'; Stem = 'vehTruck_vehicle11'; Physics = 'PA_vehicle11_Truck'; Front = 'CVW_Front_Wheel_vehTruck_vehicle11'; Rear = 'CVW_Rear_Wheel_vehTruck_vehicle11'; ThirdAxle = $true }
)
$RequiredCityAssets = @('Rig\ABP_Vehicle.uasset', 'Material\M_Veh_CarPaint.uasset')
foreach ($VehicleDefinition in $CityVehicleDefinitions) {
	$RequiredCityAssets += @(
		"$($VehicleDefinition.Folder)\Mesh\SKM_$($VehicleDefinition.Stem).uasset",
		"$($VehicleDefinition.Folder)\Mesh\SM_$($VehicleDefinition.Stem)_No_Wheel.uasset",
		"$($VehicleDefinition.Folder)\Physics\$($VehicleDefinition.Physics).uasset",
		"$($VehicleDefinition.Folder)\Physics\$($VehicleDefinition.Front).uasset",
		"$($VehicleDefinition.Folder)\Physics\$($VehicleDefinition.Rear).uasset",
		"$($VehicleDefinition.Folder)\Mesh\SM_Wheel_Front_L_$($VehicleDefinition.Stem).uasset",
		"$($VehicleDefinition.Folder)\Mesh\SM_Wheel_Front_R_$($VehicleDefinition.Stem).uasset",
		"$($VehicleDefinition.Folder)\Mesh\SM_Wheel_Rear_L_$($VehicleDefinition.Stem).uasset",
		"$($VehicleDefinition.Folder)\Mesh\SM_Wheel_Rear_R_$($VehicleDefinition.Stem).uasset"
	)
	if ($VehicleDefinition.ThirdAxle) {
		$RequiredCityAssets += @(
			"$($VehicleDefinition.Folder)\Mesh\SM_Wheel_Axel3_L_$($VehicleDefinition.Stem).uasset",
			"$($VehicleDefinition.Folder)\Mesh\SM_Wheel_Axel3_R_$($VehicleDefinition.Stem).uasset"
		)
	}
}
foreach ($RelativePath in $RequiredCityAssets) {
	$SourceAsset = Join-Path $CitySourceContent $RelativePath
	if (-not (Test-Path -LiteralPath $SourceAsset -PathType Leaf)) {
		throw "Licensed City Sample vehicle source is missing: $SourceAsset. Install the local Epic City Sample Vehicles content before packaging."
	}
}

$CitySampleSourceFolders = @('Rig', 'Material', 'Texture')
foreach ($Folder in $CityVehicleFolders) {
	$CitySampleSourceFolders += @("$Folder\Mesh", "$Folder\Physics")
}
foreach ($Folder in @('Materials', 'Skeletons', 'Textures')) {
	$SourceFolder = Join-Path $SourceContent $Folder
	if (-not (Test-Path -LiteralPath $SourceFolder -PathType Container)) {
		throw "Licensed Fab vehicle dependency folder is missing: $SourceFolder"
	}
}
foreach ($RelativeFolder in $CitySampleSourceFolders) {
	$SourceFolder = Join-Path $CitySourceContent $RelativeFolder
	if (-not (Test-Path -LiteralPath $SourceFolder -PathType Container)) {
		throw "Licensed City Sample vehicle dependency folder is missing: $SourceFolder"
	}
}

if ($ValidateOnly) {
	Write-Output (ConvertTo-Json -Compress -InputObject @{
		status = 'passed'
		vehicle_variety_pack = (Join-Path $SourceContent 'Skeletons\SK_SportsCar.uasset')
		city_sample_vehicles = (Join-Path $CitySourceContent 'vehicle01_Van\Mesh\SKM_vehVan_vehicle01.uasset')
		checked_city_sample_vehicle_count = $CityVehicleDefinitions.Count
		copied = $false
	})
	return
}

New-Item -ItemType Directory -Force -Path $DestinationContent | Out-Null
$Folders = @('Materials', 'Skeletons', 'Textures')
foreach ($Folder in $Folders) {
	$SourceFolder = Join-Path $SourceContent $Folder
	$DestinationFolder = Join-Path $DestinationContent $Folder
	& robocopy.exe $SourceFolder $DestinationFolder /E /R:2 /W:1 /COPY:DAT /DCOPY:DAT /NFL /NDL /NP | Out-Null
	if ($LASTEXITCODE -ge 8) { throw "Could not stage licensed Fab vehicle folder $Folder (robocopy $LASTEXITCODE)." }
}

# The original Vehicle Variety Pack animation and wheel Blueprints derive from
# UE 4 PhysXVehicles classes. Runtime uses project-owned Chaos wheel classes and
# manually animated poseable meshes, so remove any stale copied legacy assets.
$LegacyBlueprints = Join-Path $DestinationContent 'Blueprints'
if (Test-Path -LiteralPath $LegacyBlueprints -PathType Container) {
	Remove-Item -LiteralPath $LegacyBlueprints -Recurse -Force
}

$SourceMeshes = Join-Path $SourceContent 'Meshes'
$DestinationMeshes = Join-Path $DestinationContent 'Meshes'
New-Item -ItemType Directory -Force -Path $DestinationMeshes | Out-Null
foreach ($MeshName in @('SM_SportsCar', 'SM_Hatchback', 'SM_Pickup', 'SM_SUV', 'SM_Truck_Box')) {
	foreach ($Extension in @('.uasset', '.uexp', '.ubulk')) {
		$SourceFile = Join-Path $SourceMeshes ($MeshName + $Extension)
		if (Test-Path -LiteralPath $SourceFile -PathType Leaf) {
			Copy-Item -LiteralPath $SourceFile -Destination $DestinationMeshes -Force
		}
	}
}

New-Item -ItemType Directory -Force -Path $CityDestinationContent | Out-Null

# Stage only runtime-used vehicle assets. The per-vehicle Rig folders contain
# obsolete PhysX animation Blueprints with broken references to removed classes;
# runtime assigns the shared Chaos-compatible ABP_Vehicle instead.
foreach ($RelativeFolder in $CitySampleSourceFolders) {
	$SourceFolder = Join-Path $CitySourceContent $RelativeFolder
	$DestinationFolder = Join-Path $CityDestinationContent $RelativeFolder
	& robocopy.exe $SourceFolder $DestinationFolder /E /R:2 /W:1 /COPY:DAT /DCOPY:DAT /NFL /NDL /NP | Out-Null
	if ($LASTEXITCODE -ge 8) { throw "Could not stage licensed City Sample vehicle folder $RelativeFolder (robocopy $LASTEXITCODE)." }
}
foreach ($Folder in $CityVehicleFolders) {
	$LegacyAnimationFolder = Join-Path (Join-Path $CityDestinationContent $Folder) 'Rig'
	if (Test-Path -LiteralPath $LegacyAnimationFolder -PathType Container) {
		Remove-Item -LiteralPath $LegacyAnimationFolder -Recurse -Force
	}
}

$ConfigPath = Join-Path $DestinationProjectRoot 'Config\DefaultGame.ini'
if (-not (Test-Path -LiteralPath $ConfigPath -PathType Leaf)) {
	throw "Staged project packaging config is missing: $ConfigPath"
}
$Config = Get-Content -LiteralPath $ConfigPath -Raw
$CookRootPaths = @(
	'/Game/VehicleVarietyPack/Skeletons',
	'/Game/VehicleVarietyPack/Meshes',
	'/Game/VehicleVarietyPack/Materials',
	'/Game/VehicleVarietyPack/Textures',
	'/Game/CitySampleVehicles/Rig'
)
foreach ($Folder in $CityVehicleFolders) {
	$CookRootPaths += "/Game/CitySampleVehicles/$Folder/Mesh"
	$CookRootPaths += "/Game/CitySampleVehicles/$Folder/Physics"
}
$CookRoots = @($CookRootPaths | ForEach-Object { '+DirectoriesToAlwaysCook=(Path="' + $_ + '")' })
$Config = $Config -replace '(?m)^\+DirectoriesToAlwaysCook=\(Path="/Game/VehicleVarietyPack"\)\s*\r?\n', ''
# Remove the broad root from an earlier staging run so it cannot keep cooking
# legacy animation Blueprints and unrelated City Sample assets on this workspace.
$Config = $Config -replace '(?m)^\+DirectoriesToAlwaysCook=\(Path="/Game/CitySampleVehicles"\)\s*\r?\n', ''
$MissingCookRoots = @($CookRoots | Where-Object { $Config -notmatch [regex]::Escape($_) })
if ($MissingCookRoots.Count -gt 0) {
	$PackagingHeader = '[/Script/UnrealEd.ProjectPackagingSettings]'
	$HeaderIndex = $Config.IndexOf($PackagingHeader, [StringComparison]::Ordinal)
	if ($HeaderIndex -lt 0) {
		$Config = $Config.TrimEnd() + "`r`n`r`n$PackagingHeader`r`n" + ($MissingCookRoots -join "`r`n") + "`r`n"
	} else {
		$InsertIndex = $HeaderIndex + $PackagingHeader.Length
		$Config = $Config.Insert($InsertIndex, "`r`n" + ($MissingCookRoots -join "`r`n"))
	}
	Set-Content -LiteralPath $ConfigPath -Value $Config -Encoding UTF8
}

$Bytes = 0
foreach ($StagedContentPath in @($DestinationContent, $CityDestinationContent)) {
	$Bytes += (Get-ChildItem -LiteralPath $StagedContentPath -Recurse -File | Measure-Object -Property Length -Sum).Sum
}
Write-Output (ConvertTo-Json -Compress -InputObject @{
	status = 'passed'
	fab_vehicle_variety_pack = 'fab:dc1ada50-2523-44b1-b0e2-a72d14076fb4'
	epic_city_sample_vehicles = 'fab:2909157b-ddfa-4cef-a925-69dc2467021f'
	staged_source_bytes = $Bytes
	public_git_source_copy = $false
	cook_roots = $CookRootPaths
})
