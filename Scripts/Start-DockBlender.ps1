[CmdletBinding()]
param([switch]$ApprovePython)
$ErrorActionPreference = 'Stop'
if (!$ApprovePython) { throw 'Ask for approval to run Blender Python before starting this session.' }
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$lab = Join-Path $root 'Saved\BlendLab'
$exe = Join-Path $lab 'blender-5.2.5-windows-x64\blender.exe'
foreach ($path in @($exe,(Join-Path $lab 'addon\blender_manifest.toml'),(Join-Path $lab 'Verified\blmcp\__main__.py'))) {
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing $path. See Docs/BLENDER_TH.md" }
}
if ([Net.NetworkInformation.IPGlobalProperties]::GetIPGlobalProperties().GetActiveTcpListeners().Port -contains 9876) {
    throw 'Port 9876 in use. Check the existing Blender session before starting another.'
}
Push-Location -LiteralPath $lab
try {
    # Registration is scoped to this factory-default process. No preference file is changed.
    & $exe --background --factory-startup --disable-autoexec --online-mode --python-exit-code 1 --python-expr "import os,sys;sys.path.insert(0,os.getcwd());import addon;addon.register()" --command blender_mcp --host 127.0.0.1 --port 9876
    if ($LASTEXITCODE) { throw "Blender exited with $LASTEXITCODE" }
} finally { Pop-Location }
