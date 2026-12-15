[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameDir,
    [switch]$Benchmark,
    [string]$PreviousTestSave
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$program = Join-Path (Resolve-Path -LiteralPath $GameDir).Path 'MyProject\Binaries\Win64\MyProject.exe'
if (!(Test-Path -LiteralPath $program -PathType Leaf)) { throw 'Select the Windows folder of a Development package.' }
$run = Join-Path $root ('Saved\DockChecks\' + (Get-Date -Format yyyyMMdd-HHmmss-fff))
New-Item -ItemType Directory -Path $run | Out-Null
Write-Host "Test output: $run"

function Invoke-DockCheck([string]$Name,[string]$Flag,[string]$Profile,[int]$Width,[string]$Marker) {
    $log = Join-Path $run "$Name.log"
    $flags = @("-Dock$Flag",'-unattended','-NoSplash','-NoSound','-NoSteam','-FORCELOGFLUSH',
        '-RenderOffscreen','-windowed','-d3d11',"-ResX=$Width",('-ResY=' + ($Width*9/16)),
        ('-abslog="' + $log + '"'),('-UserDir="' + $Profile + '"'))
    if (!$Benchmark) { $flags += '-ExecCmds="t.MaxFPS 45"' }
    $process = Start-Process -FilePath $program -ArgumentList $flags -WorkingDirectory (Split-Path $program) -WindowStyle Hidden -PassThru
    if (!$process.WaitForExit(150000)) { throw "Timed out. Inspect $log" }
    $lines = Get-Content -LiteralPath $log -Raw
    if ($process.ExitCode -ne 0 -or !$lines.Contains($Marker) -or $lines -match 'Fatal error:|Assertion failed:|Ensure condition failed:') {
        throw "Unexpected result. Inspect $log"
    }
    Select-String -LiteralPath $log -SimpleMatch $Marker | ForEach-Object Line
}

if ($Benchmark) {
    Invoke-DockCheck 'Perf' 'Bench' (Join-Path $run 'Solo') 1920 'DOCK_BENCH 1920x1080 quality=1 vsync=0 cap=0.0'
    return
}
foreach ($width in 1280,1920) {
    $profile = Join-Path $run "Dock$width"
    Invoke-DockCheck "UI$width" 'Inspect' $profile $width 'DOCK_INSPECT complete'
    $images = Get-ChildItem -Path $profile -Recurse -File -Filter '*.png'
    foreach ($name in 'Lobby','Store','Rotate','Confirm','Poor','Locker','Skins','Profile','Missions','Practice','Side','Family0','Family1','Family2','Family3','Family4','Family5') {
        if ($images.Name -notcontains "$name.png") { throw "Missing $name at $width" }
    }
}
Invoke-DockCheck 'Reload' 'Restore' $profile 1920 'DOCK_RESTORED gp=100 equipped=V02 backup=0'
if ($PreviousTestSave) {
    # Only use a copy of an earlier DockInspect fixture (100 GP, V02 equipped).
    $legacy = Join-Path $run 'PreviousVersion'
    $saveFolder = Join-Path $legacy 'Saved\SaveGames'
    New-Item -ItemType Directory -Path $saveFolder | Out-Null
    Copy-Item -LiteralPath $PreviousTestSave -Destination (Join-Path $saveFolder 'DockProfile.sav')
    Invoke-DockCheck 'OldSave' 'Restore' $legacy 1280 'DOCK_RESTORED gp=100 equipped=V02 backup=0'
}
# Inject damage into a new fixture only. Keep both original test saves intact.
$recovery = Join-Path $run 'Recovery'
$dir = Join-Path $recovery 'Saved\SaveGames'
New-Item -ItemType Directory -Path $dir | Out-Null
Copy-Item -LiteralPath (Join-Path $profile 'Saved\SaveGames\DockProfile.sav.bak') -Destination $dir
[IO.File]::WriteAllBytes((Join-Path $dir 'DockProfile.sav'),[byte[]](11,22,33))
Invoke-DockCheck 'Recovery' 'Restore' $recovery 1280 'DOCK_RESTORED gp=100 equipped=V02 backup=1'
Write-Host "PASS: shop, locker, equip, practice, save, restore and recovery. Inspect screenshots in $run"
