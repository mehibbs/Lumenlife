# Render the regular wild opening in an isolated game process with sound off.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(ParameterSetName='Shipping')][string]$Windows,
    [Parameter(ParameterSetName='Shipping')][switch]$Launcher,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine='C:\Program Files\Epic Games\UE_5.8',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Dawn',
    [uint32]$Seed=709,[int]$Width=1920,[int]$Height=1080,[switch]$Social
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if($Editor){
    $exe=(Resolve-Path -LiteralPath "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe").Path
    $working=$root
    $flags=@(('"' + $root + '\Lumenlife.uproject"'),'-game','-NoLiveCoding','-NoP4','-ddc=InstalledNoZenLocalFallback')
}else{
    if(!$Windows){$Windows="$root\Saved\Package\Windows"}
    if ($Launcher -and (Test-Path -LiteralPath "$Windows/Engine.exe")) {
        throw 'The desktop menu has its own opening test. Use Tests/Simulate/Run.ps1 -Phase intro or omit -Launcher for the isolated Dawn diagnostic.'
    }
    $entry=if($Launcher){'Lumenlife.exe'}else{'Lumenlife\Binaries\Win64\Lumenlife-Win64-Shipping.exe'}
    $exe=(Resolve-Path -LiteralPath (Join-Path $Windows $entry)).Path
    $working=Split-Path $exe -Parent
    $flags=@()
}
$run='Dawn-'+[guid]::NewGuid().ToString('N').Substring(0,10)
$dest=(New-Item -ItemType Directory -Path "$root\Saved\Checks\$Tag\$run").FullName
$report=Join-Path $dest 'Saved\Dawn'
$flags+=@('-LumeDawnProof',"-LumeSeed=$Seed",'-NoSound','-RenderOffscreen','-windowed','-NoVSync',
    '-NoSplash','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',
    '-ForceRes',"-ResX=$Width","-ResY=$Height",('-UserDir="'+$dest+'"'),('-abslog="'+$dest+'\Dawn.log"'))
if($Social){$flags+='-LumeSocial'}
$start=[DateTime]::UtcNow
$p=Start-Process -FilePath $exe -WorkingDirectory $working -ArgumentList $flags -WindowStyle Hidden -PassThru
"Dawn proof PID $($p.Id) in $dest"
if(!$p.WaitForExit(360000)){throw "Dawn proof timed out, inspect PID $($p.Id) in $dest"}
if(Test-Path -LiteralPath "$report\Failure.txt"){throw (Get-Content -Raw -LiteralPath "$report\Failure.txt")}
if($p.ExitCode -ne 0){throw "Dawn proof exited $($p.ExitCode)"}
if(Get-ChildItem -LiteralPath $dest -Filter '*.lumen' -Recurse -File){throw 'Dawn proof created a world save'}
$record=Get-Item -LiteralPath "$report\Verified.txt"
$line=Get-Content -Raw -LiteralPath $record.FullName
if($record.LastWriteTimeUtc -lt $start -or $line -notmatch "^LUMEN_DAWN_DONE seed=$Seed focus=[1-9]\d* decisions=[1-9]\d* tick=277 world=\d+ tide=\d+ frames=32$"){
    throw "Incomplete dawn verification in $report"
}
if($Seed -eq 709){
    $expected=if($Social){'world=1761443520 tide=810532983'}else{'world=15181611 tide=2013595611'}
    if(!$line.Contains($expected)){throw 'Wrong opening rules'}
}
$line
Add-Type -AssemblyName System.Drawing
$frames=@(Get-ChildItem -LiteralPath $report -Filter '*.png' -File)
if($frames.Count -ne 32){throw "Expected 32 frames, got $($frames.Count)"}
foreach($file in $frames){
    if($file.LastWriteTimeUtc -lt $start){throw "Stale image $($file.Name)"}
    $image=[System.Drawing.Bitmap]::new($file.FullName)
    try{
        if($image.Width -ne $Width -or $image.Height -ne $Height){throw "Wrong size for $($file.Name)"}
    }finally{$image.Dispose()}
}

# Compare the exact same simulation moment with and without H. Count
# conspicuously brighter samples and omit the corners with the skip hint.
function Measure-DawnOverlay([string]$Foreground,[string]$Background="$Foreground-clean"){
    $visible=[System.Drawing.Bitmap]::new("$report\$Foreground.png")
    $clean=[System.Drawing.Bitmap]::new("$report\$Background.png")
    try{
        $step=[Math]::Max(1,[int]($Height/180))
        $lit=0
        for($y=$step;$y -lt $Height*.93;$y+=$step){
            for($x=$step;$x -lt $Width;$x+=$step){
                $a=$visible.GetPixel($x,$y)
                $b=$clean.GetPixel($x,$y)
                if(($a.R+$a.G+$a.B)-($b.R+$b.G+$b.B) -gt 180){$lit++}
            }
        }
        return $lit*$step*$step/($Height*$Height)
    }finally{$visible.Dispose();$clean.Dispose()}
}
$title=Measure-DawnOverlay '02.70'
foreach($moment in '06.65','09.60','12.75','16.10','18.95'){
    if((Measure-DawnOverlay $moment) -lt .001){throw "Missing opening words at $moment"}
}
$dive=Measure-DawnOverlay '23.30'
$network=Measure-DawnOverlay '29.80'
$learning=Measure-DawnOverlay '33.50'
$paused=Measure-DawnOverlay '29.80-paused' '29.80'
'Bright overlay samples at title {0:F4}, dive {1:F4}, network {2:F4}, learning {3:F4}, pause {4:F4}' -f $title,$dive,$network,$learning,$paused
if($title -lt .005){throw 'Title missing at sunrise'}
if($dive -gt .0005){throw 'Unexpected overlay over the dive'}
if($network -lt .001 -or $learning -lt .001){throw 'Missing neural or learning display'}
if($paused -lt .001){throw 'Missing technical breakdown on pause'}
"PASS five opening lines, pause, natural handoff, both skips, live continuation and 32 images in $report"
