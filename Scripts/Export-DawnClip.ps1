# Windows PowerShell 5.1 uses the Windows media encoder. No network or extra encoder required.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Frames)
$ErrorActionPreference = 'Stop'
if ($PSVersionTable.PSEdition -ne 'Desktop') { throw 'Run with Windows PowerShell 5.1 (powershell.exe).' }
$dir = (Resolve-Path -LiteralPath $Frames).Path
Add-Type -AssemblyName System.Runtime.WindowsRuntime
$null = [Windows.Media.Editing.MediaComposition, Windows.Media.Editing, ContentType=WindowsRuntime]
$null = [Windows.Media.Editing.MediaClip, Windows.Media.Editing, ContentType=WindowsRuntime]
$null = [Windows.Media.MediaProperties.MediaEncodingProfile, Windows.Media.MediaProperties, ContentType=WindowsRuntime]
$null = [Windows.Media.Transcoding.TranscodeFailureReason, Windows.Media.Transcoding, ContentType=WindowsRuntime]
$null = [Windows.Storage.StorageFile, Windows.Storage, ContentType=WindowsRuntime]
$null = [Windows.Storage.StorageFolder, Windows.Storage, ContentType=WindowsRuntime]
function Read-DawnOperation($Op,[Type]$Type,[switch]$Progress) {
    $methods = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
        $_.Name -eq 'AsTask' -and $_.GetParameters().Length -eq 1 -and $_.IsGenericMethod
    }
    if ($Progress) {
        $method = $methods | Where-Object { $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperationWithProgress' + [char]96 + '2' }
        $task = $method.MakeGenericMethod($Type,[double]).Invoke($null,@($Op))
    } else {
        $method = $methods | Where-Object { $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation' + [char]96 + '1' }
        $task = $method.MakeGenericMethod($Type).Invoke($null,@($Op))
    }
    $task.GetAwaiter().GetResult()
}
$movie = New-Object Windows.Media.Editing.MediaComposition
foreach ($n in 0..179) {
    $png = (Resolve-Path -LiteralPath (Join-Path $dir ('Dawn{0:D3}.png' -f $n))).Path
    $file = Read-DawnOperation ([Windows.Storage.StorageFile]::GetFileFromPathAsync($png)) ([Windows.Storage.StorageFile])
    $duration = [TimeSpan]::FromTicks([long]([Math]::Round(($n+1)*1e7/30)-[Math]::Round($n*1e7/30)))
    $clip = Read-DawnOperation ([Windows.Media.Editing.MediaClip]::CreateFromImageFileAsync($file,$duration)) ([Windows.Media.Editing.MediaClip])
    [System.Collections.Generic.ICollection[Windows.Media.Editing.MediaClip]].GetMethod("Add").Invoke($movie.Clips, @($clip))
}
$profile = [Windows.Media.MediaProperties.MediaEncodingProfile]::CreateMp4('HD720p')
$profile.Video.Bitrate = 12000000
$profile.Video.FrameRate.Numerator = 30
$profile.Video.FrameRate.Denominator = 1
$profile.Audio = $null
$folder = Read-DawnOperation ([Windows.Storage.StorageFolder]::GetFolderFromPathAsync($dir)) ([Windows.Storage.StorageFolder])
$output = Read-DawnOperation ($folder.CreateFileAsync('Warehouse-Duel-Motion.mp4','GenerateUniqueName')) ([Windows.Storage.StorageFile])
$status = Read-DawnOperation ($movie.RenderToFileAsync($output,'Precise',$profile)) ([Windows.Media.Transcoding.TranscodeFailureReason]) -Progress
if ($status.ToString() -ne 'None') { throw "Encoding failed: $status" }
$video = Read-DawnOperation ([Windows.Media.Editing.MediaClip]::CreateFromFileAsync($output)) ([Windows.Media.Editing.MediaClip])
$stream = $video.GetVideoEncodingProperties()
if ([math]::Abs($video.OriginalDuration.TotalSeconds-6) -gt .08 -or $stream.Width -ne 1280 -or $stream.Height -ne 720) {
    throw 'Unexpected clip duration or frame size.'
}
Write-Output $output.Path
