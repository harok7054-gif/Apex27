[CmdletBinding()]
param(
    [ValidateSet('Check','Play','Editor','Win64','Android')]
    [string]$Mode='Play',
    [string]$EngineRoot=$env:UE_ROOT
)
$ErrorActionPreference='Stop'
$project=Join-Path $PSScriptRoot 'Apex27.uproject'
if (-not $EngineRoot) {
    $install=Get-ItemProperty -Path 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.6' -ErrorAction SilentlyContinue
    $EngineRoot=$install.InstalledDirectory
}
if (-not $EngineRoot) { $EngineRoot='C:\Program Files\Epic Games\UE_5.6' }
$editor=Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$commandlet=Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$build=Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$uat=Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
$material=Join-Path $PSScriptRoot 'Tools\material.py'
$asset=Join-Path $PSScriptRoot 'Content\ApexAssets\M_ApexVertex.uasset'
$bodyAsset=Join-Path $PSScriptRoot 'Content\ApexAssets\M_ApexBody.uasset'
$missing=@($editor,$commandlet,$build,$uat) | Where-Object { -not (Test-Path -LiteralPath $_ -PathType Leaf) }
if ($missing) {
    Write-Output "Unreal Engine tools missing in $EngineRoot"
    Write-Output 'Set UE_ROOT to a UE 5.6 installation or use -EngineRoot D:\Epic\UE_5.6'
    Write-Output 'The standalone WebGL build is Play\Apex27.html.'
    if ($Mode -eq 'Check') { return }
    throw 'Unreal Engine tools not found.'
}
if ($Mode -eq 'Check') {
    Write-Output "Unreal Editor and build scripts found at $EngineRoot"
    return
}
& $build Apex27Editor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { throw "Editor target failed ($LASTEXITCODE)." }
if (-not (Test-Path -LiteralPath $asset) -or -not (Test-Path -LiteralPath $bodyAsset)) {
    & $commandlet $project -run=pythonscript "-script=$material" -unattended -nop4 -nosplash -nullrhi -stdout
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $asset) -or -not (Test-Path -LiteralPath $bodyAsset)) {
        throw 'Creating the track or body material failed. See Saved\Logs\Apex27.log and check PythonScriptPlugin.'
    }
}
if ($Mode -eq 'Play') {
    & $editor $project /Engine/Maps/Entry -game -windowed -ResX=1360 -ResY=768
} elseif ($Mode -eq 'Editor') {
    & $editor $project
} else {
    $dest=Join-Path $PSScriptRoot "Builds\$Mode"
    $settings=@('BuildCookRun',"-project=$project",'-nop4','-utf8output','-unattended','-build','-cook',
        '-stage','-pak','-package','-archive',"-archivedirectory=$dest",'-clientconfig=Development',
        "-platform=$Mode",'-map=/Engine/Maps/Entry')
    if ($Mode -eq 'Android') { $settings+='-cookflavor=ASTC' }
    & $uat @settings
    if ($LASTEXITCODE -ne 0) { throw "Packaging failed ($LASTEXITCODE)." }
    Write-Output "Package created in $dest"
}
