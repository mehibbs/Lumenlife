# Use a fresh profile. Only the final mid-carry round trip writes a save.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(ParameterSetName='Shipping')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine='C:\Program Files\Epic Games\UE_5.8',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Reach',
    [ValidateRange(640,8192)][int]$Width=1920,[ValidateRange(480,8192)][int]$Height=1080,[switch]$Large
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
$run='Reach-'+[guid]::NewGuid().ToString('N').Substring(0,10)
$dest=(New-Item -ItemType Directory -Path "$root\Saved\Checks\$Tag\$run").FullName
$report=Join-Path $dest 'Saved\WithinReach'
$flags+=@('-LumeProof','-LumeReachProof','-NoSound','-RenderOffscreen','-windowed','-NoVSync',
    '-NoSplash','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',
    '-ForceRes',"-ResX=$Width","-ResY=$Height",('-UserDir="'+$dest+'"'),('-abslog="'+$dest+'\Reach.log"'))
if($Large){$flags+='-LumeReachLarge'}
$start=[DateTime]::UtcNow
$p=Start-Process -FilePath $exe -WorkingDirectory $working -ArgumentList $flags -WindowStyle Hidden -PassThru
"Reach PID $($p.Id) in $dest"
if(!$p.WaitForExit(360000)){throw "Timeout in Reach check, inspect PID $($p.Id)"}
if(Test-Path -LiteralPath "$report\Failure.txt"){throw (Get-Content -Raw -LiteralPath "$report\Failure.txt")}
if($p.ExitCode -ne 0){throw "Reach check exited $($p.ExitCode)"}
$record=Get-Item -LiteralPath "$report/Verified.txt"
if($record.LastWriteTimeUtc -lt $start -or (Get-Content -Raw $record.FullName) -cne 'PASS 709 71002 71028'){
    throw 'Incomplete Within Reach proof'
}
$saves=@(Get-ChildItem -LiteralPath $dest -Filter '*.lumen' -File -Recurse)
if($saves.Count -ne 1 -or $saves[0].Directory.Name -cne 'ProofWorlds140' -or
   $saves[0].Name -notlike 'Lumenlife-129Reach-709-10869-107-*'){throw 'Unexpected save after preview'}
$json=Get-Content -Raw -LiteralPath $saves[0].FullName | ConvertFrom-Json
if($json.schema -ne 129001 -or $json.rules -ne 100 -or $json.checksum -ne 631505320 -or
   $json.tide -ne 1346826539 -or !$json.rulesHash -or !$json.bodyHash -or !$json.lightsHash){
    throw 'Unexpected mid-carry checkpoint'
}
Add-Type -AssemblyName System.Drawing
$names='Worlds','Before','Contact','Outline','Above','Family','Site','Meal','Comparison','Miss','Timing','Notes','Live'
$names+='EmptyHand','Unclaimed','Series','Recipient','Neighbour'
if(@(Get-ChildItem -LiteralPath $report -Filter '*.png' -File).Count -ne $names.Count){throw 'Unexpected view count'}
$seen=@{}
foreach($name in $names){
    $file=Get-Item -LiteralPath "$report/$name.png"
    if($file.LastWriteTimeUtc -lt $start){throw "Stale capture $name"}
    $hash=(Get-FileHash -LiteralPath $file.FullName).Hash
    if($seen.ContainsKey($hash)){throw "Duplicate view $name and $($seen[$hash])"}
    $seen[$hash]=$name
    $image=[System.Drawing.Bitmap]::new($file.FullName)
    try{
        if($image.Width -ne $Width -or $image.Height -ne $Height){throw "Wrong size for $name"}
    }finally{$image.Dispose()}
}
"PASS $($names.Count) views at $Width x $Height, four archived encounters, three opportunities, live and rewound sweeps in $report"
