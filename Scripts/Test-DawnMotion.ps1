[CmdletBinding()]
param([Parameter(Mandatory)][string]$GameDir,[switch]$Observer)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$program = (Resolve-Path (Join-Path $GameDir 'MyProject\Binaries\Win64\MyProject.exe')).Path
$run = Join-Path $root ('Saved\DawnMotion\' + (Get-Date -Format yyyyMMdd-HHmmss-fff))
New-Item -ItemType Directory $run | Out-Null
$log = Join-Path $run 'Motion.log'
$profile = Join-Path $run 'Profile'
$flags = @('-DockMotion','-unattended','-windowed','-nosound','-NoSteam','-NoSplash','-RenderOffscreen',
    '-FORCELOGFLUSH','-d3d11','-ResX=1280','-ResY=720','-benchmark','-fps=30','-benchmarkseconds=120',
    ('-abslog="' + $log + '"'),('-UserDir="' + $profile + '"'))
if ($Observer) { $flags += '-DockObserver' }
Write-Host "Motion test $run"
$process = Start-Process -FilePath $program -WorkingDirectory (Split-Path $program) -ArgumentList $flags -WindowStyle Hidden -PassThru
if (!$process.WaitForExit(180000)) { throw "Timed out. Inspect $log" }
$lines = Get-Content -LiteralPath $log -Raw
if ($process.ExitCode -or $lines -match 'Fatal error:|Assertion failed:|Ensure condition failed:|LogMaterial: Error:|Failed to compile Material') {
    throw "Motion run failed. Inspect $log"
}
$frames = Join-Path $profile 'Saved\Screenshots\Windows'
foreach ($frame in 0..179) {
    $png = Get-Item -LiteralPath (Join-Path $frames ('Dawn{0:D3}.png' -f $frame))
    if ($png.Length -lt 50000) { throw "Incomplete screenshot $png" }
}
$marker = 'DOCK_MOTION walk=1 run=1 jump=1 crouch=1 side=1 back=1 switch=1'
if (!$lines.Contains($marker)) { throw "Did not observe all motion states. Inspect $log" }
if (!$lines.Contains('DOCK_GAIT forward=1 backward=1 left=1 right=1')) { throw "Incorrect gait. Inspect $log" }
if ($Observer) {
    foreach ($pose in 'DOCK_AIR feet lifted','DOCK_CROUCH lowered','DOCK_CROUCH recovered') {
        if (!$lines.Contains($pose)) { throw "Missing $pose. Inspect $log" }
    }
}
Write-Output $frames
