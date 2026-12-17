[CmdletBinding()]
param(
    [ValidateSet('Check','Editor','Development','Shipping')]
    [string]$Target = 'Check',
    [switch]$NoPCH,
    [string]$Engine = 'C:\Program Files\Epic Games\UE_5.9\Engine',
    [string]$OutputRoot
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
if (!$PSBoundParameters.ContainsKey('OutputRoot')) { $OutputRoot = Join-Path $root 'Packaged' }
$project = Join-Path $root 'MyProject.uproject'
$version = Get-Content (Join-Path $Engine 'Build\Build.version') -Raw | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 9) { throw 'Expected Unreal Engine 5.9' }
$build = Join-Path $Engine 'Build\BatchFiles\Build.bat'
$uat = Join-Path $Engine 'Build\BatchFiles\RunUAT.bat'
$editor = Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
foreach ($file in @($build,$uat,$editor,(Join-Path $Engine 'Content\Slate\Fonts\NotoSansThai-Regular.ttf'))) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing $file" }
}
$ini = Get-Content (Join-Path $root 'Config\DefaultEngine.ini') -Raw
$package = Get-Content (Join-Path $root 'Config\DefaultGame.ini') -Raw
if ($package -notmatch '(?m)^ProjectVersion=(\d+\.\d+\.\d+)\s*$') { throw 'Missing ProjectVersion in DefaultGame.ini' }
$gameVersion = $Matches[1]
if (!$ini.Contains('GameDefaultMap=/Game/Maps/DawnDuelMenu') -or !$ini.Contains('GlobalDefaultGameMode=/Script/MyProject.D2GameMode') -or !$ini.Contains('GameInstanceClass=/Script/MyProject.D2GameInstance')) { throw 'Incorrect game startup configuration' }
$required = @('Maps\DawnDuelMenu.umap','Maps\DawnWarehouse01.umap','Characters\Mannequins\Meshes\SKM_Manny_Simple.uasset','Characters\Mannequins\Anims\Unarmed\ABP_Unarmed.uasset','Input\IMC_Default.uasset')
foreach ($map in @('DawnDuelMenu','DawnWarehouse01')) {
    if (!$package.Contains("/Game/Maps/$map")) { throw "Map missing from cook list: $map" }
}
foreach ($key in @('Crouch','Fire','Jump','Look','Move','Reload','Sprint')) { $required += "Input\IA_$key.uasset" }
foreach ($asset in @('Confirm','Step','Round','Vent','Pulse','M_Hazard02')) { $required += "Dock\$asset.uasset" }
$required += 'Dawn\Kit\DA_Dawn.uasset','Armory\M_Forged.uasset','Armory\SM_Gloves.uasset'
$required += 'Dawn\Animation\BS_DockMotion.uasset','Characters\Mannequins\Anims\Rifle\MF_Rifle_Idle_ADS.uasset'
foreach ($gait in 'Walk','Jog') {
    foreach ($direction in 'Fwd','Bwd','Left','Right','Fwd_Left','Fwd_Right','Bwd_Left','Bwd_Right') {
        $required += "Characters\Mannequins\Anims\Rifle\$gait\MF_Rifle_${gait}_$direction.uasset"
    }
}
foreach ($part in 'Beacon','Barrier','BayA','BayB','CargoA','CargoB','Crate','Dock','DrumA','DrumB','Floor','Frost','Gantry','Lane','Light','MarkA','MarkB','Pier','Ramp','Roof','Truss','Wall') {
    $required += "Dawn\Kit\SM_$part.uasset"
}
foreach ($part in 'SKM_Dock07','SM_Dock07Gloves','M_D07_Amber','M_D07_Canvas','M_D07_Ivory','M_D07_Rubber','M_D07_Signal','M_D07_Slate','M_D07_Trim') {
    $required += "Dawn\Operator\$part.uasset"
}
foreach ($family in 'V','W','T','P','S','N') {
    foreach ($variant in 1..4) { $required += "Dawn\Kit\SM_${family}0$variant.uasset" }
}
foreach ($entry in $required) {
    if (!(Test-Path -LiteralPath (Join-Path $root "Content\$entry") -PathType Leaf)) { throw "Missing $entry" }
}
$files = Get-ChildItem (Join-Path $root 'Content') -Recurse -File | Where-Object Extension -In '.umap','.uasset'
foreach ($file in $files) {
    $reader = [IO.BinaryReader]::new([IO.File]::OpenRead($file.FullName))
    try {
        if ($reader.ReadUInt32() -ne 2653586369) { throw "Invalid Unreal package or LFS pointer: $($file.FullName)" }
    } finally { $reader.Dispose() }
}
Write-Host "Content preflight OK ($($files.Count) Unreal packages)."
if ($Target -eq 'Check') { return }

& $build MyProjectEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=4
if ($LASTEXITCODE -ne 0) { throw "Editor build failed ($LASTEXITCODE). See the first compiler error or UnrealBuildTool log above." }
$report = Join-Path $root ('Saved\DuelTests\' + [guid]::NewGuid().ToString('N'))
& $editor $project -unattended -nop4 -nosound -nullrhi -NoSplash -stdout '-ExecCmds=Automation RunTests WarehouseDuel' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$report"
if ($LASTEXITCODE -ne 0) { throw "Automation failed ($LASTEXITCODE)" }
$results = Get-Content (Join-Path $report 'index.json') -Raw -Encoding UTF8 | ConvertFrom-Json
if (!$results.succeeded -or $results.failed -or $results.notRun) { throw "Check automation report $report" }
if ($Target -eq 'Editor') { return }

$dest = Join-Path ([IO.Path]::GetFullPath($OutputRoot)) "$Target-$(Get-Date -Format yyyyMMdd-HHmmss)"
if (Test-Path -LiteralPath $dest) { throw "Output already exists: $dest" }
$extra = @()
if ($NoPCH) { $extra += '-ubtargs=-NoPCH' }
$materialFailure = $null
& $uat BuildCookRun "-project=$project" -noP4 -unattended -platform=Win64 "-clientconfig=$Target" -build -cook '-map=DawnDuelMenu+DawnWarehouse01' -stage -pak -iostore -prereqs -package -archive "-archivedirectory=$dest" -nodebuginfo @extra |
    ForEach-Object {
        if (!$materialFailure -and $_ -match 'Failed to compile Material|LogMaterial: Error:') { $materialFailure = $_ }
        $_
    }
if ($LASTEXITCODE -ne 0) { throw "BuildCookRun failed ($LASTEXITCODE)" }
if ($materialFailure) { throw "Cannot package with missing materials. $materialFailure" }
$game = Join-Path $dest 'Windows'
if (!(Test-Path -LiteralPath (Join-Path $game 'MyProject.exe'))) { throw 'Missing packaged executable' }
if (!(Get-ChildItem (Join-Path $game 'MyProject\Content\Paks') -Filter '*.utoc' -File)) { throw 'Cooked content missing' }
foreach ($doc in 'README_TH.md','HOW_TO_PLAY_TH.md','MULTIPLAYER_SETUP_TH.md','CHANGELOG.md','ASSET_REGISTER.csv') {
    Copy-Item -LiteralPath (Join-Path $root "Docs\$doc") -Destination $game
}
foreach ($notice in 'Noto_License.txt','ROBOTO_License.txt') {
    Copy-Item -LiteralPath (Join-Path $Engine "Source\ThirdParty\Licenses\$notice") -Destination $game
}
$zip = Join-Path $dest "ProjectFPS-v$gameVersion-Windows.zip"
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($game,$zip)
& (Join-Path $PSScriptRoot 'Test-WarehouseArchive.ps1') -GameDir $game -ArchivePath $zip
