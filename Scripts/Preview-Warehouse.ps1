[CmdletBinding()]
param(
    [switch]$Capture,
    [switch]$Dawn,
    [string]$Engine = 'C:\Program Files\Epic Games\UE_5.9\Engine'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$editor = Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
if (!(Test-Path -LiteralPath $editor)) { throw "Unreal Editor missing: $editor" }

# Isolate the map from the C++ module so artists can inspect it without an SDK.
$lab = Join-Path $root 'Saved\WarehousePreview'
$content = Join-Path $root 'Content'
if ($Dawn) {
    $content = Join-Path $root 'Saved\Dawn14\Content'
    $lab = Join-Path $root 'Saved\DawnWarehousePreview'
    if (!(Test-Path -LiteralPath "$content\Dawn" -PathType Container)) { throw 'Prepare the Dawn surface preview first.' }
}
$project = Join-Path $lab 'WarehousePreview.uproject'
foreach ($dir in 'Config','Content\Maps','Content\Dock','Content\Shift') {
    New-Item -ItemType Directory -Path (Join-Path $lab $dir) -Force | Out-Null
}
Set-Content -LiteralPath $project -Encoding ASCII -Value '{"FileVersion":3,"EngineAssociation":"5.9","Plugins":[{"Name":"EnhancedInput","Enabled":true}]}'
$engineConfig = Get-Content (Join-Path $root 'Config\DefaultEngine.ini')
$start = $engineConfig.IndexOf('[/Script/Engine.RendererSettings]')
$end = $engineConfig.IndexOf('[/Script/LinuxTargetPlatform.LinuxTargetSettings]')
if ($start -lt 0 -or $end -le $start) { throw 'Renderer config not found' }
$engineConfig[$start..($end-1)] | Set-Content -LiteralPath (Join-Path $lab 'Config\DefaultEngine.ini') -Encoding ASCII
Copy-Item -LiteralPath (Join-Path $root 'Config\DefaultInput.ini') -Destination (Join-Path $lab 'Config')
Copy-Item -LiteralPath (Join-Path $content 'Maps\DawnWarehouse01.umap') -Destination (Join-Path $lab 'Content\Maps')
Copy-Item -Path (Join-Path $content 'Dock\M_*.uasset') -Destination (Join-Path $lab 'Content\Dock')
Get-ChildItem (Join-Path $content 'Shift') -File -Filter '*.uasset' |
    Where-Object Name -NotMatch '^(DA_Shift|SM_[VWTPSN]0[1-4])\.' |
    Copy-Item -Destination (Join-Path $lab 'Content\Shift')
# Keep the original package paths of versioned materials, textures and scenery.
if (Test-Path -LiteralPath "$content\Dawn") {
    Get-ChildItem "$content\Dawn" -Recurse -File -Filter '*.uasset' |
        Where-Object { $_.FullName -notmatch '\\(Animation|Operator)\\' -and $_.Name -notmatch '^(DA_Dawn|SM_[VWTPSN]0[1-4])\.' } |
        ForEach-Object {
            $dest = Join-Path "$lab\Content" $_.DirectoryName.Substring($content.Length + 1)
            New-Item -ItemType Directory -Path $dest -Force | Out-Null
            Copy-Item -LiteralPath $_.FullName -Destination $dest
        }
}
$flags = @($project,'/Game/Maps/DawnWarehouse01','-game','-d3d11','-NoSplash','-NoLiveCoding','-windowed','-ResX=1280','-ResY=720','-NoAsyncShaderCompile')
if ($Capture) {
    $flags += @('-RenderOffscreen','-unattended','-nosound','-benchmark','-fps=30','-benchmarkseconds=4','-ExecCmds=r.HighResScreenshotDelay 30,HighResShot 1280x720')
}
$since = Get-Date
& $editor @flags
if ($LASTEXITCODE -ne 0) { throw "Preview failed ($LASTEXITCODE)" }
if ($Capture) {
    $screen = Get-ChildItem (Join-Path $lab 'Saved\Screenshots') -Filter '*.png' -File -Recurse |
        Where-Object LastWriteTime -GE $since | Sort-Object LastWriteTime -Descending | Select-Object -First 1
    if (!$screen -or $screen.Length -lt 50000) { throw 'No detailed frame captured' }
    Write-Output $screen.FullName
}
