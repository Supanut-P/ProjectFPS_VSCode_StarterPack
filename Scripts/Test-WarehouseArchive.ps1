[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$GameDir,
    [Parameter(Mandatory)][string]$ArchivePath
)
$ErrorActionPreference = 'Stop'
$game = (Resolve-Path -LiteralPath $GameDir).Path.TrimEnd('\')
$zip = (Resolve-Path -LiteralPath $ArchivePath).Path
Add-Type -AssemblyName System.IO.Compression.FileSystem
$pending = @{}
foreach ($file in (Get-ChildItem -LiteralPath $game -Recurse -File -Force)) {
    $name = $file.FullName.Substring($game.Length+1).Replace('\','/')
    if ($name -match '(^|/)(Saved|BlendLab|ArtSource|DawnQA|DawnMotion)(/|$)|\.(blend|fbx|sav|pdb)$') {
        throw "Developer files or player data in distribution: $name"
    }
    $pending.Add($name,$file)
}
foreach ($name in 'MyProject.exe','README_TH.md','HOW_TO_PLAY_TH.md','MULTIPLAYER_SETUP_TH.md','ASSET_REGISTER.csv','CHANGELOG.md','Noto_License.txt','ROBOTO_License.txt') {
    if (!$pending.ContainsKey($name)) { throw "Missing $name" }
}
if (!$pending.ContainsKey('MyProject/Binaries/Win64/MyProject-Win64-Shipping.exe') -and
    !$pending.ContainsKey('MyProject/Binaries/Win64/MyProject.exe')) { throw 'Missing game binary' }
foreach ($ext in 'utoc','ucas','pak') {
    if (!$pending.ContainsKey("MyProject/Content/Paks/MyProject-Windows.$ext")) { throw "Missing .$ext game container" }
}
$count = $pending.Count
$archive = [IO.Compression.ZipFile]::OpenRead($zip)
try {
    foreach ($entry in $archive.Entries) {
        $name = $entry.FullName.Replace('\','/')
        if ($name.EndsWith('/')) { continue }
        $file = $pending[$name]
        if (!$file -or $file.Length -ne $entry.Length) { throw "Unexpected, repeated or truncated file: $name" }
        $stream = $entry.Open()
        try { $hash = (Get-FileHash -Algorithm SHA256 -InputStream $stream).Hash }
        finally { $stream.Dispose() }
        if ($hash -ne (Get-FileHash -Algorithm SHA256 -LiteralPath $file.FullName).Hash) {
            throw "SHA-256 mismatch: $name"
        }
        $pending.Remove($name)
    }
} finally { $archive.Dispose() }
if ($pending.Count) { throw "Missing files from archive: $($pending.Keys -join ', ')" }
Write-Host "PASS: verified $count files by SHA-256"
Get-FileHash -LiteralPath $zip -Algorithm SHA256
