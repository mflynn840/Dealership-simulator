[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)] [string]$PackageDirectory,
    [string]$OutputPath = (Join-Path $PWD 'installer.exe'),
    [string]$SetupStub = (Join-Path $PSScriptRoot '..\Installers\windows\EnterpriseCounty-Setup.exe')
)

$ErrorActionPreference = 'Stop'
$PackageDirectory = (Resolve-Path -LiteralPath $PackageDirectory).Path
$SetupStub = (Resolve-Path -LiteralPath $SetupStub).Path
$OutputPath = [IO.Path]::GetFullPath($OutputPath)
$GameExe = Get-ChildItem -LiteralPath $PackageDirectory -Filter 'EnterpriseCounty.exe' -File -Recurse | Select-Object -First 1
if (-not $GameExe) { throw "Packaged EnterpriseCounty.exe not found below $PackageDirectory" }

# UAT archives the game executable under EnterpriseCounty/Binaries/Win64,
# while the runnable distribution also needs Engine, Content, and config files.
$packageRoot = $GameExe.Directory
while ($packageRoot -and -not (
    (Test-Path -LiteralPath (Join-Path $packageRoot.FullName 'Engine') -PathType Container) -and
    (Test-Path -LiteralPath (Join-Path $packageRoot.FullName 'EnterpriseCounty') -PathType Container)
)) {
    $packageRoot = $packageRoot.Parent
}
if (-not $packageRoot) {
    throw "Could not find the staged package root containing Engine and EnterpriseCounty above $($GameExe.FullName)"
}
$pakDirectory = Join-Path $packageRoot.FullName 'EnterpriseCounty\Content\Paks'
if (-not (Test-Path -LiteralPath (Join-Path $packageRoot.FullName 'Engine\Config\StagedBuild_EnterpriseCounty.ini') -PathType Leaf)) {
    throw "Staged package is missing Engine/Config/StagedBuild_EnterpriseCounty.ini: $($packageRoot.FullName)"
}
if (-not (Test-Path -LiteralPath (Join-Path $packageRoot.FullName 'EnterpriseCounty\Binaries\Win64\EnterpriseCounty-Win64-Shipping.exe') -PathType Leaf)) {
    throw "Staged package is missing the Win64 Shipping target binary: $($packageRoot.FullName)"
}
foreach ($extension in @('*.pak', '*.ucas', '*.utoc')) {
    if (-not (Get-ChildItem -LiteralPath $pakDirectory -Filter $extension -File -ErrorAction SilentlyContinue | Select-Object -First 1)) {
        throw "Staged package is missing $extension cooked content under $pakDirectory"
    }
}

$stage = Join-Path ([IO.Path]::GetTempPath()) ('EnterpriseCountyRelease-' + [guid]::NewGuid().ToString('N'))
$payload = Join-Path $stage 'Windows'
$zip = $stage + '.zip'
New-Item -ItemType Directory -Force -Path $payload | Out-Null
try {
    $copy = Start-Process -FilePath 'robocopy.exe' -ArgumentList @(
        ('"' + $packageRoot.FullName + '"'), ('"' + $payload + '"'), '/MIR', '/R:2', '/W:1', '/NFL', '/NDL', '/NP'
    ) -Wait -PassThru -NoNewWindow
    if ($copy.ExitCode -ge 8) { throw "Robocopy payload staging failed with code $($copy.ExitCode)" }

    # PDBs are diagnostics-only and are not needed to launch the Shipping game.
    # Omit them before compression to keep the standalone asset small.
    $symbols = @(Get-ChildItem -LiteralPath $payload -Filter '*.pdb' -File -Recurse)
    $symbolBytes = ($symbols | Measure-Object -Property Length -Sum).Sum
    foreach ($symbol in $symbols) {
        Remove-Item -LiteralPath $symbol.FullName -Force
    }

    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [IO.Compression.ZipFile]::CreateFromDirectory($stage, $zip, [IO.Compression.CompressionLevel]::Optimal, $false)
    $stubBytes = [IO.File]::ReadAllBytes($SetupStub)
    $zipInfo = Get-Item -LiteralPath $zip
    $footerLength = [BitConverter]::GetBytes([uint64]$zipInfo.Length)
    $magic = [Text.Encoding]::ASCII.GetBytes('ECPAYLD1')
    $outDir = Split-Path -Parent $OutputPath
    New-Item -ItemType Directory -Force -Path $outDir | Out-Null
    $stream = [IO.File]::Open($OutputPath, [IO.FileMode]::Create, [IO.FileAccess]::Write, [IO.FileShare]::None)
    try {
        $stream.Write($stubBytes, 0, $stubBytes.Length)
        $archive = [IO.File]::OpenRead($zip)
        try { $archive.CopyTo($stream, 4MB) } finally { $archive.Dispose() }
        $stream.Write($footerLength, 0, $footerLength.Length)
        $stream.Write($magic, 0, $magic.Length)
    } finally { $stream.Dispose() }
    $installerBytes = (Get-Item -LiteralPath $OutputPath).Length
    $githubReleaseAssetLimit = [long](2GB)
    if ($installerBytes -ge $githubReleaseAssetLimit) {
        Remove-Item -LiteralPath $OutputPath -Force
        throw "Installer is $installerBytes bytes; GitHub release assets must be smaller than $githubReleaseAssetLimit bytes."
    }
    Write-Output (ConvertTo-Json -Compress -InputObject @{
        status = 'passed'; installer = $OutputPath; bytes = $installerBytes
        sha256 = (Get-FileHash -Algorithm SHA256 -LiteralPath $OutputPath).Hash
        pdb_symbols_omitted = $symbols.Count; pdb_symbol_bytes_omitted = $symbolBytes
        payload_root = 'Windows'; package_root = $packageRoot.FullName; game_executable = $GameExe.FullName
    })
} finally {
    Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $zip -Force -ErrorAction SilentlyContinue
}
