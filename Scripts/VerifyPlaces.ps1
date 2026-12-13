# Use an isolated user directory. This proof must not save or load a world.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(ParameterSetName='Shipping')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine='C:\Program Files\Epic Games\UE_5.8',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Places',
    [ValidateRange(640,8192)][int]$Width=1920,[ValidateRange(480,8192)][int]$Height=1080
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if($Editor){
    $exe=(Resolve-Path -LiteralPath "$Engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe").Path
    $working=$root
    $flags=@(('"' + $root + '\Lumenlife.uproject"'),'-game','-NoLiveCoding','-NoP4','-ddc=InstalledNoZenLocalFallback')
}else{
    if(!$Windows){$Windows="$root\Saved\Package\Windows"}
    $exe=(Resolve-Path -LiteralPath "$Windows\Lumenlife\Binaries\Win64\Lumenlife-Win64-Shipping.exe").Path
    $working=Split-Path $exe -Parent
    $flags=@()
}
$run='Places-'+[guid]::NewGuid().ToString('N').Substring(0,10)
$dest=(New-Item -ItemType Directory -Path "$root\Saved\Checks\$Tag\$run").FullName
$report=Join-Path $dest 'Saved\Places'
$flags+=@('-LumeProof','-LumePlacesProof','-NoSound','-RenderOffscreen','-windowed','-NoVSync',
    '-NoSplash','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',
    '-ForceRes',"-ResX=$Width","-ResY=$Height",('-UserDir="'+$dest+'"'),('-abslog="'+$dest+'\Places.log"'))
$start=[DateTime]::UtcNow
$p=Start-Process -FilePath $exe -WorkingDirectory $working -ArgumentList $flags -WindowStyle Hidden -PassThru
"Places PID $($p.Id) in $dest"
if(!$p.WaitForExit(360000)){throw "Timeout in Places check, inspect PID $($p.Id)"}
if(Test-Path -LiteralPath "$report\Failure.txt"){throw (Get-Content -Raw -LiteralPath "$report\Failure.txt")}
if($p.ExitCode -ne 0){throw "Places check exited $($p.ExitCode)"}
$record=Get-Item -LiteralPath "$report\Verified.txt"
$line=Get-Content -Raw -LiteralPath $record.FullName
if($record.LastWriteTimeUtc -lt $start -or $line -cne 'LUMEN_PLACES_DONE seed=709 tick=9600 world=2582052840 tide=2560111041 memory=1353585997 frames=10'){
    throw "Incomplete Places proof in $report"
}
$line
if(Get-ChildItem -LiteralPath $dest -Filter '*.lumen' -File -Recurse){throw 'Places proof wrote a world save'}
Add-Type -AssemblyName System.Drawing
$names='Perry','Empty','Before','Return','Finn','Nia','Food','Crossing','None','Live'
if(@(Get-ChildItem -LiteralPath $report -Filter '*.png' -File).Count -ne $names.Count){throw 'Unexpected number of Places views'}
$scale=[Math]::Min($Width/1440.0,$Height/810.0)
foreach($name in $names){
    $file=Get-Item -LiteralPath "$report\$name.png"
    if($file.LastWriteTimeUtc -lt $start){throw "Stale image $name"}
    $image=[System.Drawing.Bitmap]::new($file.FullName)
    try{
        if($image.Width -ne $Width -or $image.Height -ne $Height){throw "Wrong size for $name"}
        if($name -in 'None','Live'){continue}
        # Inspect the route region alone, away from titles, lists and metrics.
        $lit=0
        for($y=-194;$y -le 188;$y+=2){
            for($x=-308;$x -lt 288;$x+=2){
                $c=$image.GetPixel([int]($Width/2+$scale*$x),[int]($Height/2+$scale*$y))
                if($c.G -gt 175 -and ($c.R -gt 185 -or $c.B -gt 185)){$lit++}
            }
        }
        if($lit -lt 35){throw "Missing path in $name"}
    }finally{$image.Dispose()}
}
"PASS 10 views at $Width x $Height, both rules, three place types, visible gaps, cursor and input isolation in $report"
