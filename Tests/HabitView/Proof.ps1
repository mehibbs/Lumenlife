# Run on a compiled game in the graphics slot. A new profile isolates all
# reads from Worlds. No actual save is expected, even on the blocked S key.
[CmdletBinding(DefaultParameterSetName='Editor')]
param(
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine = "$env:ProgramFiles/Epic Games/UE_5.8",
    [Parameter(Mandatory,ParameterSetName='Shipping')][string]$Windows,
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag = 'Habit',
    [ValidateRange(1280,8192)][int]$Width = 1920,
    [ValidateRange(720,4320)][int]$Height = 1080,
    [switch]$Large
)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if ($Editor) {
    $exe = (Resolve-Path -LiteralPath "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe").Path
    $working = $root
    $flags = @(('"'+$root+'/Lumenlife.uproject"'),'-game','-NoLiveCoding','-NoP4','-ddc=InstalledNoZenLocalFallback')
} else {
    $exe = (Resolve-Path -LiteralPath "$Windows/Lumenlife/Binaries/Win64/Lumenlife-Win64-Shipping.exe").Path
    $working = Split-Path $exe -Parent
    $flags = @()
}
$run = 'Habit-' + [guid]::NewGuid().ToString('N').Substring(0,10)
$dest = (New-Item -ItemType Directory -Path "$root/Saved/Checks/$Tag/$run").FullName
$report = "$dest/Saved/HabitProof"
$flags += @('-LumeProof','-LumeHabitProof','-NoSound','-RenderOffscreen','-windowed','-NoVSync',
    '-NoSplash','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',
    '-ForceRes',"-ResX=$Width","-ResY=$Height",('-UserDir="'+$dest+'"'),('-abslog="'+$dest+'/Habit.log"'))
if ($Large) { $flags += '-LumeHabitLarge' }
$job = Start-Process -FilePath $exe -WorkingDirectory $working -ArgumentList $flags -WindowStyle Hidden -PassThru
Write-Output "Habit PID $($job.Id) in $dest"
if (!$job.WaitForExit(360000)) { throw "Habit proof timeout, inspect PID $($job.Id)" }
if (Test-Path -LiteralPath "$report/Failure.txt") { throw (Get-Content -Raw -LiteralPath "$report/Failure.txt") }
if ($job.ExitCode) { throw "Habit proof exited $($job.ExitCode)" }
$result = (Get-Content -Raw -LiteralPath "$report/Verified.txt").Trim()
if ($result -cnotmatch '^LUMEN_HABIT_DONE seed=709 tick=385\.5 world=\d+ tide=\d+ recording=71001 id=8 turns=7$') {
    throw 'Incomplete return receipt'
}
if (Get-ChildItem -LiteralPath $dest -Filter '*.lumen*' -File -Recurse) { throw 'Unexpected save' }
Add-Type -AssemblyName System.Drawing
$views = 'Recording','Reversal','Birth','Removed','Delay'
$seen = @{}
foreach ($name in $views + @('Worlds','Return')) {
    $path = "$report/$name.png"
    $bitmap = [System.Drawing.Bitmap]::new($path)
    try {
        if ($bitmap.Width -ne $Width -or $bitmap.Height -ne $Height) { throw "Wrong dimensions in $path" }
        $lit = 0
        for ($y = 0; $y -lt $Height; $y += 8) {
            for ($x = 0; $x -lt $Width; $x += 8) {
                if ($bitmap.GetPixel($x,$y).G -gt 120) { ++$lit }
            }
        }
        if ($lit -lt 50) { throw "Blank capture in $path" }
    } finally {
        $bitmap.Dispose()
    }
    $hash = (Get-FileHash -LiteralPath $path).Hash
    if ($seen.ContainsKey($hash) -and !($name -eq 'Return' -and $seen[$hash] -eq 'Worlds')) {
        throw "Duplicate study view $path"
    }
    $seen[$hash] = $name
}
Write-Output "$result in $report"
