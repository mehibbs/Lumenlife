#requires -Version 7
# Verify an observer journey in a new profile, including the real HUD hit list.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(Mandatory)][ValidateSet('Camera','Frond','Revisit','Observation','Director')][string]$Route,
    [Parameter(Mandatory,ParameterSetName='Shipping')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [string]$Engine = "$env:ProgramFiles/Epic Games/UE_5.8",
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag = 'Observation',
    [ValidateRange(640,8192)][int]$Width = 1920,
    [ValidateRange(480,8192)][int]$Height = 1080
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$profile = New-Item -ItemType Directory -Path "$root/Saved/Checks/$Tag/$Route-$([guid]::NewGuid().ToString('N'))"
$flags = @()
if ($Editor) {
    $exe = "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    $cwd = $root
    $flags += @(('"'+$root+'/Lumenlife.uproject"'),'-game','-NoLiveCoding','-NoP4','-ddc=InstalledNoZenLocalFallback')
} else {
    $exe = (Resolve-Path "$Windows/Lumenlife/Binaries/Win64/Lumenlife-Win64-Shipping.exe").Path
    $cwd = Split-Path $exe -Parent
}
switch ($Route) {
    Camera {
        $flags += @('-LumeWatchView','-LumeSeed=709')
        $folder = 'WatchView'
        $expected = 'LUMEN_WATCH_VIEW_DONE seed=709 cursor=285.00000 world=3036513665 tide=281612609'
        $stills = 'FreeRoam','LookCloser','JustNow'
    }
    Frond {
        $flags += @('-LumeFrondProof','-LumeSeed=71003')
        $folder = 'FrondFollow'
        $expected = 'LUMEN_FROND_DONE seed=71003 piece=118 born=4058 tick=12585 world=884318756 tide=1857522478'
        $stills = 'Held','Joined'
    }
    Director {
        $flags += @('-LumeDirectorProof','-LumeSeed=71003')
        $folder = 'PatientCamera'
        $expected = 'LUMEN_DIRECTOR_DONE seed=71003 tick=12585 world=884318756 tide=1857522478'
        $stills = 'Animal','Held','Joined','Manual'
    }
    Observation {
        $flags += @('-LumeObservationProof','-LumeSeed=71003')
        $folder = 'Observation'
        $expected = 'LUMEN_OBSERVATION_DONE sea=71003 piece=118 visitor=148 birth=121 frames=4'
        $stills = '01-chooser','02-placement','03-visit','04-kept'
    }
    Revisit {
        $flags += @('-LumeRevisitProof','-LumeSeed=71003')
        $folder = 'Revisit'
        $expected = 'LUMEN_REVISIT_DONE seed=71003 tick=16045 world=1201799081 tide=2714091386'
        $stills = 'Held','Joined','Moved'
    }
}
$log = "$($profile.FullName)/Run.log"
$output = "$($profile.FullName)/Saved/$folder"
$flags += @('-LumeProof','-RenderOffscreen','-windowed','-NoSound','-NoVSync','-Unattended','-NoSplash',
    '-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages','-ForceRes',"-ResX=$Width","-ResY=$Height",
    ('-UserDir="'+$profile.FullName+'"'),('-abslog="'+$log+'"'))
$job = Start-Process -FilePath $exe -WorkingDirectory $cwd -ArgumentList $flags -PassThru -WindowStyle Hidden
Write-Output "$Route PID $($job.Id) in $output"
if (!$job.WaitForExit(300000)) { throw "Check PID $($job.Id) before another launch" }
if (Test-Path "$output/Failure.txt") { throw (Get-Content "$output/Failure.txt" -Raw) }
if ($job.ExitCode) { throw "$Route exited $($job.ExitCode)" }
$actual = (Get-Content "$output/Verified.txt" -Raw).Trim()
if ($actual -cne $expected) { throw "Unexpected endpoint $actual" }
if ($Editor -and !(Select-String -LiteralPath $log -SimpleMatch $actual -Quiet)) { throw 'Missing editor receipt' }
if (Get-ChildItem $profile.FullName -Recurse -File -Filter '*.lumen') { throw 'Unexpected world save' }
Add-Type -AssemblyName System.Drawing
$hashes = foreach ($name in $stills) {
    $file = "$output/$name.png"
    $image = [System.Drawing.Bitmap]::new($file)
    try {
        if ($image.Width -ne $Width -or $image.Height -ne $Height) { throw "$name has the wrong resolution" }
    } finally {
        $image.Dispose()
    }
    (Get-FileHash $file).Hash
}
if (($hashes | Sort-Object -Unique).Count -ne $stills.Count) { throw 'Identical captures' }
if ($Route -eq 'Camera') {
    $photos = @(Get-ChildItem "$($profile.FullName)/Saved/Gallery/Photos" -Filter '*.png' -File)
    if ($photos.Count -ne 1) { throw 'Expected one F8 photograph' }
}
Write-Output "PASS $actual at $Width x $Height"
