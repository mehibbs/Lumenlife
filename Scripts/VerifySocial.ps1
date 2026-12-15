# Verify live decisions, past records and real input routing at a requested size.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(ParameterSetName='Shipping')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine='C:\Program Files\Epic Games\UE_5.8',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='SecondNature',
    [int]$Width=1920,[int]$Height=1080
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
$run='Memory-'+[guid]::NewGuid().ToString('N').Substring(0,10)
$dest=(New-Item -ItemType Directory -Path "$root\Saved\Checks\$Tag\$run").FullName
$report=Join-Path $dest 'Saved\Social'
$flags+=@('-LumeProof','-LumeSocial','-NoSound','-RenderOffscreen','-windowed','-NoVSync',
    '-NoSplash','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',
    '-ForceRes',"-ResX=$Width","-ResY=$Height",('-UserDir="'+$dest+'"'),('-abslog="'+$dest+'\Memory.log"'))
$start=[DateTime]::UtcNow
$p=Start-Process -FilePath $exe -WorkingDirectory $working -ArgumentList $flags -WindowStyle Hidden -PassThru
"Social memory PID $($p.Id) in $dest"
if(!$p.WaitForExit(360000)){throw "Timeout in social memory check, inspect PID $($p.Id)"}
if(Test-Path -LiteralPath "$report\Failure.txt"){throw (Get-Content -Raw -LiteralPath "$report\Failure.txt")}
if($p.ExitCode -ne 0){throw "Social memory check exited $($p.ExitCode)"}
$record=Get-Item -LiteralPath "$report\Verified.txt"
$line=Get-Content -Raw -LiteralPath $record.FullName
if($record.LastWriteTimeUtc -lt $start -or $line -cne 'LUMEN_SOCIAL_DONE seed=709 tick=9600 world=2582052840 tide=2560111041 memory=1353585997 frames=27'){
    throw "Incomplete memory proof in $report"
}
$line
$saves=@(Get-ChildItem -LiteralPath $dest -File -Recurse -Filter '*.lumen')
if($saves.Count -ne 2){throw 'Expected a live and a rewind save'}
foreach($save in $saves){
    if($save.Directory.Name -cne 'ProofWorlds139' -or $save.Name -notlike 'Lumenlife-129W-709-9600-*'){throw 'Unexpected save location or identity'}
    $json=Get-Content -Raw -LiteralPath $save.FullName | ConvertFrom-Json
    if($json.format -ne 'lumen-12.9' -or $json.schema -ne 129001 -or $json.policy -ne 'second-nature-9' -or
       $json.rules -ne 4 -or $json.rulesHash -ne 0 -or $json.bodyHash -ne 0 -or $json.lightsHash -ne 0 -or
       $json.social -ne 1353585997 -or $json.checksum -ne 2582052840 -or $json.tide -ne 2560111041){throw 'Unexpected checkpoint state'}
}
Add-Type -AssemblyName System.Drawing
$frames=@(Get-ChildItem -LiteralPath $report -Filter '*.png' -File)
$expected=@('inspect','otis','peer','large','neighbours','encounters','decision','family','founder',
    'before','past','expired','worlds','dead','history','earlier','reverse','filter','medium','large-history',
    'large-reverse','before-drain','apart','none','no-record','meal','dead-peer')
if($frames.Count -ne $expected.Count){throw 'Missing memory views'}
$seen=@{}
for($i=0;$i -lt $expected.Count;$i++){
    $name='{0:00}-{1}.png' -f ($i+1),$expected[$i]
    $hash=(Get-FileHash -LiteralPath "$report\$name" -Algorithm SHA256).Hash
    if($seen.ContainsKey($hash)){throw "Duplicate views $name and $($seen[$hash])"}
    $seen[$hash]=$name
}
foreach($file in $frames){
    if($file.LastWriteTimeUtc -lt $start){throw "Stale image $($file.Name)"}
    $image=[System.Drawing.Bitmap]::new($file.FullName)
    try{
        if($image.Width -ne $Width -or $image.Height -ne $Height){throw "Wrong size for $($file.Name)"}
        $range=0
        for($x=0;$x -lt $Width;$x+=7){
            for($y=0;$y -lt $Height;$y+=7){if($image.GetPixel($x,$y).G -gt 175){$range++}}
        }
        if($range -lt 40){throw "No visible content in $($file.Name)"}
    }finally{$image.Dispose()}
}
"PASS $($frames.Count) views at $Width x $Height, both perspectives, navigation, two saves, extinction and exact continuation in $report"
