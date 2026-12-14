# The default phase only checks the launch arguments. Run uses a prebuilt
# editor and a fresh isolated profile. Report can recheck an existing run.
[CmdletBinding()]
param(
    [ValidateSet('Check','Run','Report')][string]$Phase = 'Check',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag = 'Guide125',
    [string]$Engine = (Join-Path $env:ProgramFiles 'Epic Games/UE_5.8')
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot/../..").Path
$folder = "$root/Saved/GuideShelf/$Tag"
$profile = "$folder/Profile"
$saved = "$profile/Saved"
$dir = "$saved/GuideProof"
$arguments = @(
    ('"'+$root+'/Lumenlife.uproject"'),'-game','-RenderOffscreen','-windowed','-ResX=1920','-ResY=1080',
    '-ForceRes','-NoVSync','-NoLoadingScreen','-Unattended','-NoP4','-NoSplash','-NoSound','-NoLiveCoding',
    '-NoCrashDialog','-NoScreenMessages','-ddc=InstalledNoZenLocalFallback','-LumeProof','-LumeGuideProof',
    '-LumeSeed=709',('-UserDir="'+$profile+'"'),('-abslog="'+$folder+'/Game.log"')
)
if ($Phase -eq 'Check') {
    if ($arguments -notcontains '-LumeProof' -or $arguments -notcontains '-LumeGuideProof' -or
        !($arguments -like '-UserDir=*') -or $arguments -notcontains '-LumeSeed=709') { throw 'Missing isolated proof flags' }
    Write-Output 'PASS isolated proof arguments. No game launched.'
    return
}
if ($Phase -eq 'Run') {
    New-Item -ItemType Directory -Path $folder | Out-Null
    New-Item -ItemType Directory -Path $profile | Out-Null
    $editor = "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
    $job = Start-Process -FilePath $editor -WorkingDirectory $root -ArgumentList $arguments -WindowStyle Hidden -PassThru
    if (!$job.WaitForExit(600000)) { throw "Inspect PID $($job.Id) before releasing the slot" }
    if ($job.ExitCode) { throw "Proof failed. Inspect $folder/Game.log" }
}
$done = 'LUMEN_GUIDE_DONE seed=709 tick=277 pages=1 photos=1'
if ((Get-Content -Raw -LiteralPath "$dir/Verified.txt").Trim() -cne $done -or
    !(Select-String -LiteralPath "$folder/Game.log" -SimpleMatch -Pattern $done -Quiet) -or
    (Select-String -LiteralPath "$folder/Game.log" -Pattern 'LUMEN_GUIDE_FAILED|Fatal error:|: Error:' -Quiet)) {
    throw 'Guide proof did not complete cleanly'
}
if (Test-Path -LiteralPath "$saved/FieldGuide1") { throw 'Unexpected player shelf' }
$worlds = @(Get-ChildItem -LiteralPath $profile -Filter '*.lumen' -Recurse -File)
if ($worlds.Count -ne 1 -or $worlds[0].Directory.Name -notmatch '^ProofWorlds\d+$') { throw 'Unexpected save profile' }
$gallery = @(Get-ChildItem -LiteralPath "$saved/Gallery/Photos" -Filter 'LivingLight-709-277-*.png' -File)
if ($gallery.Count -ne 1) { throw 'Independent F8 photograph missing' }
Add-Type -AssemblyName System.Drawing
foreach ($path in "$dir/Page.png","$dir/Shelf.png","$dir/Restored.png",$gallery[0].FullName) {
    $image = [System.Drawing.Bitmap]::new($path)
    try {
        if ($image.Width -ne 1920 -or $image.Height -ne 1080) { throw "Wrong dimensions in $path" }
        $lit = 0
        for ($y = 0; $y -lt 1080; $y += 8) {
            for ($x = 0; $x -lt 1920; $x += 8) {
                if ($image.GetPixel($x,$y).G -gt 60) { ++$lit }
            }
        }
        if ($lit -lt 10) { throw "No visible content in $path" }
    } finally {
        $image.Dispose()
    }
}
Write-Output "PASS $done. Review captures in $dir"
