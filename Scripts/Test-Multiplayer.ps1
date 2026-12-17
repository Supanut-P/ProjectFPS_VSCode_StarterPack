[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameDir
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$program = Join-Path (Resolve-Path -LiteralPath $GameDir).Path 'MyProject\Binaries\Win64\MyProject.exe'
if (!(Test-Path -LiteralPath $program -PathType Leaf)) { throw 'Use the Windows folder from a Development build.' }
$run = Join-Path $root ('Saved\DuelNetwork\' + (Get-Date -Format yyyyMMdd-HHmmss))
New-Item -ItemType Directory -Path $run | Out-Null
Write-Host "Test output: $run"

function Start-DuelPeer([string]$Role) {
    $profile = Join-Path $run $Role
    $log = Join-Path $run "$Role.log"
    $flags = @("-DuelSmoke$Role",'-unattended','-FORCELOGFLUSH','-nosound','-RenderOffscreen','-windowed','-ResX=1280','-ResY=720','-NoSplash','-MULTIHOME=127.0.0.1','-NoSteam','-d3d11',('-abslog="' + $log + '"'),('-UserDir="' + $profile + '"'),'-ExecCmds="t.MaxFPS 45"')
    Start-Process -FilePath $program -WorkingDirectory (Split-Path $program) -ArgumentList $flags -PassThru -WindowStyle Hidden
}

$server = Start-DuelPeer Host
$limit = (Get-Date).AddSeconds(80)
do {
    Start-Sleep -Seconds 1
    if ($server.HasExited -or (Get-Date) -gt $limit) { throw "Host unavailable. See $run\Host.log" }
} until ((Test-Path "$run\Host.log") -and (Select-String -Path "$run\Host.log" -SimpleMatch 'DUEL_TEST Host listening' -Quiet))
$guest = Start-DuelPeer Guest
$limit = (Get-Date).AddSeconds(185)
while (!$server.HasExited -or !$guest.HasExited) {
    if ((Get-Date) -gt $limit) { throw "Timed out. Inspect $run" }
    Start-Sleep -Seconds 2
}
if ($server.ExitCode -ne 0 -or $guest.ExitCode -ne 0) { throw "Unexpected process exits $($server.ExitCode) and $($guest.ExitCode)" }
foreach ($role in 'Host','Guest') {
    $lines = Get-Content -LiteralPath "$run\$role.log" -Raw
    $expected = @('both slots replicated','verified 24 models first and third person with DOCK07 body and gloves','rewards verified','score replicated','respawn confirmed','finished round=3 self=0 other=0')
    if ($role -eq 'Host') { $expected += 'finished round=1 self=10 other=0','finished round=2 self=0 other=10','back to practice' }
    else { $expected += 'finished round=1 self=0 other=10','finished round=2 self=10 other=0','returned to menu' }
    if ($lines.Contains("DUEL_TEST $role range=")) {
        foreach ($distance in 1500,750,260) {
            $expected += "range=$distance"
            $shot = Join-Path $run "$role\Saved\Screenshots\Windows\${role}Range$distance.png"
            if (!(Test-Path -LiteralPath $shot -PathType Leaf)) { throw "Missing $shot" }
        }
    }
    foreach ($i in 1..3) { $expected += "playing round=$i players=2" }
    foreach ($entry in $expected) {
        if (!$lines.Contains("DUEL_TEST $role $entry")) { throw "Missing $role $entry. See $run" }
    }
    if ($lines -match 'Fatal error:|Assertion failed:|Ensure condition failed:|DUEL_TEST timeout|LogMaterial: Error:|Failed to compile Material') { throw "Runtime error. See $run\$role.log" }
}
Write-Host "PASS: two game processes, three rounds, score, respawn, rematch, disconnect. Logs: $run"
