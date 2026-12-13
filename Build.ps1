param([string]$Engine = "C:\Program Files\Epic Games\UE_5.5", [switch]$Play)
$ErrorActionPreference = 'Stop'
$Project = Join-Path $PSScriptRoot 'Eversince.uproject'
$Build = Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
$Editor = Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
if (!(Test-Path $Build) -or !(Test-Path $Editor)) { throw "UE 5.5 missing at $Engine. Set -Engine to your installation." }
& $Build EversinceEditor Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE) { throw 'Editor build failed' }
& $Editor $Project -run=pythonscript "-script=$PSScriptRoot\Tools\materials.py" -unattended -AllowCommandletRendering -NoSound -stdout
if ($LASTEXITCODE) { throw 'Asset import failed' }
foreach ($name in 'M_Atlas','M_Land','M_Sea','M_Alloy','M_Village') {
    if (!(Test-Path "$PSScriptRoot\Content\Art\$name.uasset")) { throw "Missing $name" }
}
if ($Play) {
    & "$Engine\Engine\Binaries\Win64\UnrealEditor.exe" $Project -game -windowed -ResX=1280 -ResY=720 -log
}
