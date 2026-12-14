#requires -Version 7
# Compare the same nine camera records with independently isolated saves.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Windows,
    [Parameter(Mandatory)][string]$Baseline,
    [ValidateRange(1280,3840)][int]$Width = 3840,
    [ValidateRange(720,2160)][int]$Height = 2160,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag = 'Return'
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$run = New-Item -ItemType Directory -Path "$root/Saved/ReturnView/$Tag"

function Invoke-ReturnCapture([string]$Folder, [string]$Name, [string]$Route) {
    $binary = (Resolve-Path -LiteralPath "$Folder/Lumenlife/Binaries/Win64/Lumenlife-Win64-Shipping.exe").Path
    $profile = (New-Item -ItemType Directory -Path "$run/$Name").FullName
    $hash = (Get-FileHash -LiteralPath $binary).Hash
    $flags = @('-RenderOffscreen','-windowed','-ForceRes',"-ResX=$Width","-ResY=$Height",
        '-NoVSync','-NoSplash','-NoLoadingScreen','-Unattended','-NoCrashDialog','-NoScreenMessages',
        '-NoSound','-LumeProof','-LumeSeed=709',$Route,('-UserDir="'+$profile+'"'),('-abslog="'+$profile+'/Run.log"'))
    $start = [DateTime]::UtcNow
    $job = Start-Process -FilePath $binary -WorkingDirectory (Split-Path $binary -Parent) -WindowStyle Hidden -ArgumentList $flags -PassThru
    Write-Host "$Name PID $($job.Id) SHA-256 $hash"
    if (!$job.WaitForExit(600000)) { throw "Inspect PID $($job.Id) before another launch" }
    if ($job.ExitCode -or (Get-FileHash -LiteralPath $binary).Hash -ne $hash) { throw "Invalid $Name run" }
    if (Get-ChildItem -LiteralPath $profile -Recurse -Filter '*.lumen' -File) { throw "Unexpected save in $Name" }
    if ($Route -eq '-LumeLearnProof') {
        & "$root/Scripts/CheckLearn.ps1" -UserDir $profile -Since $start -Width $Width -Height $Height
        return
    }
    $gallery = @(Get-ChildItem -LiteralPath "$profile/Saved/Gallery" -Directory)
    if ($gallery.Count -ne 1) { throw "Missing unique $Name gallery" }
    return $gallery[0].FullName
}

$prior = Invoke-ReturnCapture $Baseline Prior '-LumeCapture'
& "$root/Scripts/CheckGallery.ps1" -Gallery $prior -Width $Width -Height $Height
$current = Invoke-ReturnCapture $Windows Current '-LumeCapture'
& "$root/Scripts/CheckGallery.ps1" -Gallery $current -Reference $prior -Width $Width -Height $Height
Invoke-ReturnCapture $Windows Learning '-LumeLearnProof'
