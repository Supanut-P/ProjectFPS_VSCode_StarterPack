[CmdletBinding()]
param([switch]$ConfigureOnly)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$lab = Join-Path $root 'Saved\BlendLab'
$releases = 'https://projects.blender.org/lab/blender_mcp/releases/download/v1.0.3'
$python = Join-Path $lab 'env\Scripts\python.exe'
$server = Join-Path $lab 'Verified'
function Install-DockBundle([string]$Url,[string]$File,[string]$Hash,[string]$Dest,[string]$Entry) {
    $archive = Join-Path $lab $File
    if (!(Test-Path -LiteralPath $archive)) {
        & curl.exe -fsSL --retry 2 --output $archive $Url
        if ($LASTEXITCODE) { throw "Download failed: $Url" }
    }
    if ((Get-FileHash $archive -Algorithm SHA256).Hash -ne $Hash) { throw "Unexpected SHA256: $File" }
    if (!(Test-Path -LiteralPath (Join-Path $lab $Entry))) {
        $dir = Join-Path $lab $Dest
        [IO.Directory]::CreateDirectory($dir) | Out-Null
        & tar.exe -xf $archive -C $dir
        if ($LASTEXITCODE) { throw "Extract failed: $File" }
    }
}
if (!$ConfigureOnly) {
    [IO.Directory]::CreateDirectory($lab) | Out-Null
    $app = 'blender-5.2.5-windows-x64'
    Install-DockBundle "https://download.blender.org/release/Blender5.2/$app.zip" "$app.zip" '1FAD54A676C3BB08FDCB5A2AE1EAAF02F8C492AF02BD5CA292BCDBB28B6BB29A' '.' "$app\blender.exe"
    [IO.Directory]::CreateDirectory((Join-Path $lab "$app\portable")) | Out-Null
    Install-DockBundle "$releases/mcp-1.0.3.zip" 'addon.zip' 'A7A9DA816192502E5A0A202A396444E266B47D8FC4F74AD4698048BD43040707' 'addon' 'addon\__init__.py'
    Install-DockBundle "$releases/blender-1.0.3.mcpb" 'full.zip' 'D6FE04DD17767F7C7FB452142F1F0E6787DB575DB49F3976A166142683B5B97E' 'Verified' 'Verified\blmcp\__main__.py'
    if (!(Test-Path -LiteralPath $python)) {
        & uv venv --python 3.12 (Join-Path $lab 'env')
        if ($LASTEXITCODE) { throw 'uv venv failed' }
    }
    & uv pip install --python $python --no-build 'docutils==0.23.1' 'mcp[cli]==1.30.0' 'pyyaml==6.0.5'
    if ($LASTEXITCODE) { throw 'Failed to prepare dependencies' }
}
if (!(Test-Path $python) -or !(Test-Path "$server\blmcp\__main__.py")) { throw 'Missing local runtime' }
$config = Join-Path $root '.codex\config.toml'
if ($lab.Contains("'")) { throw 'Directory name contains a quote. Configure the server manually.' }
$block = @"
[mcp_servers.dock_blender]
command = '$python'
cwd = '$server'
args = ["-m", "blmcp"]
enabled_tools = ["execute_blender_code", "get_python_api_docs", "search_api_docs"]
default_tools_approval_mode = "prompt"
tool_timeout_sec = 310
env = { BLENDER_MCP_HOST = "127.0.0.1", BLENDER_MCP_PORT = "9876" }
"@
[IO.Directory]::CreateDirectory((Split-Path $config)) | Out-Null
if (Test-Path -LiteralPath $config) {
    if ((Get-Content $config -Raw).Trim() -ceq $block.Trim()) { Write-Host 'Already configured'; return }
    Write-Output $block
    throw 'Existing project configuration preserved. Add the above section once, after review.'
}
[IO.File]::WriteAllText($config,$block+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
Write-Host "Configured $config (reload the project client). Blender is still stopped."
