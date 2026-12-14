# Run explicitly with a built editor, or pass the inner packaged executable.
# The default checks the command only. Report verifies a finished run.
[CmdletBinding()]
param(
    [ValidateSet('Check','Run','Report')][string]$Phase = 'Check',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag = 'Film126',
    [string]$Executable,
    [string]$Engine = (Join-Path $env:ProgramFiles 'Epic Games/UE_5.8')
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$folder = "$root/Saved/Film/$Tag"
$profile = "$folder/Profile"
$saved = "$profile/Saved"
$proof = "$saved/GuideProof"
$arguments = @(
    '-RenderOffscreen','-windowed','-ResX=1920','-ResY=1080','-ForceRes','-NoVSync',
    '-NoLoadingScreen','-Unattended','-NoP4','-NoSplash','-NoSound','-NoLiveCoding',
    '-NoCrashDialog','-NoScreenMessages','-LumeProof','-LumeGuideProof','-LumeFilmProof',
    '-LumeSeed=709',('-UserDir="'+$profile+'"'),('-abslog="'+$folder+'/Game.log"')
)
if (!$Executable) {
    $Executable = "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    $arguments = @(('"'+$root+'/Lumenlife.uproject"'),'-game','-ddc=InstalledNoZenLocalFallback') + $arguments
}
foreach ($flag in '-RenderOffscreen','-NoSound','-LumeProof','-LumeGuideProof','-LumeFilmProof','-LumeSeed=709') {
    if ($arguments -notcontains $flag) { throw "Missing $flag" }
}
if (!($arguments -like '-UserDir=*')) { throw 'Missing isolated profile' }
if ($Phase -eq 'Check') {
    Write-Output 'PASS isolated offscreen film arguments. No game launched.'
    return
}
if ($Phase -eq 'Run') {
    $binary = (Resolve-Path -LiteralPath $Executable).Path
    if (Test-Path -LiteralPath $folder) { throw 'Use a fresh film tag' }
    New-Item -ItemType Directory -Path $profile | Out-Null
    $job = Start-Process -FilePath $binary -WorkingDirectory (Split-Path $binary -Parent) -ArgumentList $arguments -WindowStyle Hidden -PassThru
    if (!$job.WaitForExit(600000)) { throw "Inspect PID $($job.Id) before releasing the slot" }
    if ($job.ExitCode) { throw "Proof failed. Inspect $folder/Game.log" }
}
$done = 'LUMEN_FILM_DONE seed=709 ticks=277,293,309 photos=2 records=1 return=exact'
if ((Get-Content -Raw -LiteralPath "$proof/FilmVerified.txt").Trim() -cne $done -or
    (Test-Path -LiteralPath "$proof/Failure.txt")) { throw 'Missing clean film receipt' }
if ((Test-Path -LiteralPath "$saved/FieldGuide1") -or (Test-Path -LiteralPath "$saved/Films1") -or
    (Get-ChildItem -LiteralPath $profile -Filter '*.lumen' -Recurse -File)) { throw 'Unexpected player or world data' }
Add-Type -AssemblyName System.Drawing
foreach ($name in 'Film','Gap','Return') {
    $image = [System.Drawing.Bitmap]::new("$proof/$name.png")
    try {
        if ($image.Width -ne 1920 -or $image.Height -ne 1080) { throw "Wrong size for $name" }
        $lit = 0
        for ($y = 0; $y -lt 1080; $y += 16) {
            for ($x = 0; $x -lt 1920; $x += 16) {
                if ($image.GetPixel($x,$y).G -gt 60) { ++$lit }
            }
        }
        if ($lit -lt 12) { throw "Blank frame for $name" }
    } finally {
        $image.Dispose()
    }
}
$edits = @(Get-ChildItem -LiteralPath "$saved/ProofFilms1" -Filter '*.film' -File)
$files = @(Get-ChildItem -LiteralPath "$saved/ProofFilms1" -Filter '*.html' -File)
if ($edits.Count -ne 1 -or $files.Count -ne 1 -or
    (Get-ChildItem -LiteralPath "$saved/ProofFilms1" -Filter '*.part' -File)) { throw 'Unexpected export contents' }
$isolated = "$folder/Offline"
if (!(Test-Path -LiteralPath $isolated)) {
    New-Item -ItemType Directory -Path $isolated | Out-Null
    Copy-Item -LiteralPath $files[0].FullName -Destination "$isolated/Story.html"
}
if ((Get-FileHash "$isolated/Story.html").Hash -ne (Get-FileHash $files[0].FullName).Hash) {
    throw 'Isolated copy differs from export'
}
& node "$PSScriptRoot/Pictures.cjs" "$isolated" "$saved/ProofFieldGuide1" "$proof/FilmImages.txt"
if ($LASTEXITCODE) { throw 'Offline film verification failed' }
Write-Output "PASS $done. Inspect $proof and $isolated/Story.html"
