# Phase 1 art study. Only the disposable project under Saved receives edited packages.
[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [ValidateSet('Prepare','Light','Surface','Cook')]
    [string]$Step,
    [string]$Engine = 'C:\Program Files\Epic Games\UE_5.9\Engine',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Label = 'DawnA'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$lab = Join-Path $root 'Saved\Dawn14'
$qa = Join-Path $root 'Saved\DawnQA'
$project = Join-Path $lab 'MyProject.uproject'
if ($Step -eq 'Prepare') {
    if (Test-Path $lab) { throw 'Preview already exists. Preserve the current trial before creating another.' }
    foreach ($file in 'MyProject.exe','UnrealEditor-MyProject.dll','MyProject.target') {
        if (!(Test-Path (Join-Path $root "Binaries\Win64\$file"))) { throw 'Build the baseline Development target first.' }
    }
    New-Item -ItemType Directory $lab | Out-Null
    foreach ($entry in 'MyProject.uproject','Content','Config','Source','Build','Binaries') {
        Copy-Item -LiteralPath (Join-Path $root $entry) -Destination $lab -Recurse -Exclude '*.pdb','*.exp','*.lib','*Shipping*'
    }
    return
}
if (!(Test-Path $project)) { throw 'Prepare the isolated copy first.' }
New-Item -ItemType Directory $qa -Force | Out-Null
if ($Step -eq 'Cook') {
    $dest = Join-Path $qa $Label
    if (Test-Path $dest) { throw 'Pick a new label so the previous trial is retained.' }
    $materialFailure = $null
    & (Join-Path $Engine 'Build\BatchFiles\RunUAT.bat') BuildCookRun "-project=$project" -noP4 -unattended -platform=Win64 -clientconfig=Development -skipbuild -skipbuildeditor -cook '-map=ShiftDuelMenu+ShiftWarehouse01' -stage -pak -iostore -package -archive "-archivedirectory=$dest" -nodebuginfo |
        ForEach-Object {
            if (!$materialFailure -and $_ -match 'Failed to compile Material|LogMaterial: Error:') { $materialFailure = $_ }
            $_
        }
    if ($LASTEXITCODE -or !(Test-Path "$dest\Windows\MyProject.exe")) { throw 'Trial cook or stage failed.' }
    if ($materialFailure) { throw "Trial has missing materials. $materialFailure" }
    Write-Output "$dest\Windows"
    return
}
$script = Join-Path $PSScriptRoot "Dawn-$Step.py"
& (Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe') $project -run=pythonscript "-script=$script" '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities,GeometryScripting' -unattended -nop4 -nosound -nullrhi -NoSplash -stdout
if ($LASTEXITCODE) { throw "Unreal trial step failed $Step" }
