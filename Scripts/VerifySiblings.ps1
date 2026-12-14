# Offscreen pointer, keyboard and cursor checks with a new isolated save root.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(ParameterSetName='Shipping')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine='C:\Program Files\Epic Games\UE_5.8',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Siblings',
    [int]$Width=1920,[int]$Height=1080,[switch]$Bodies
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
$name=if($Bodies){'Bodies'}else{'Siblings'}
$proof=if($Bodies){'-LumeBodyProof'}else{'-LumeSiblingProof'}
$run=$name+'-'+[guid]::NewGuid().ToString('N').Substring(0,10)
$dest=(New-Item -ItemType Directory -Path "$root\Saved\Checks\$Tag\$run").FullName
$report=Join-Path $dest 'Saved\Explorer'
$flags+=@('-LumeProof','-LumeExplorer',$proof,'-NoSound','-RenderOffscreen','-windowed','-NoVSync',
    '-NoSplash','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',
    '-ForceRes',"-ResX=$Width","-ResY=$Height",('-UserDir="'+$dest+'"'),('-abslog="'+$dest+'\Siblings.log"'))
$start=[DateTime]::UtcNow
$process=Start-Process -FilePath $exe -WorkingDirectory $working -ArgumentList $flags -WindowStyle Hidden -PassThru
"$name proof PID $($process.Id) in $dest"
if(!$process.WaitForExit(360000)){throw "Timeout in $name proof, inspect PID $($process.Id)"}
if(Test-Path -LiteralPath "$report\Failure.txt"){throw (Get-Content -Raw -LiteralPath "$report\Failure.txt")}
if($process.ExitCode -ne 0){throw "$name proof exited $($process.ExitCode)"}
$record=Get-Item -LiteralPath "$report\$name.txt"
$line=Get-Content -Raw -LiteralPath $record.FullName
$expected=if($Bodies){'LUMEN_BODIES_DONE seed=709 tick=4116 frames=9'}else{'LUMEN_SIBLINGS_DONE seed=709 world=3312381551 tide=3506400662 frames=9'}
if($record.LastWriteTimeUtc -lt $start -or $line -cne $expected){
    throw "Incomplete $name proof in $report"
}
$saves=@(Get-ChildItem -LiteralPath $dest -File -Recurse -Filter '*.lumen')
if($Bodies){
    if($saves.Count -ne 1 -or $saves[0].Directory.Name -cne 'ProofWorlds128' -or
        $saves[0].Name -notlike 'Lumenlife-128Weight-709-4116-51-*'){throw 'Wrong body proof save'}
    $save=Get-Content -LiteralPath $saves[0].FullName -Raw | ConvertFrom-Json
    if($save.rules -ne 101 -or $save.schema -ne 128001 -or $save.checksum -ne 885333702 -or
        $save.tide -ne 1716197801 -or $save.bodyHash -ne 1098258621){throw 'Wrong loaded checkpoint'}
}elseif($saves.Count){throw 'Sibling comparison created a world save'}
Add-Type -AssemblyName System.Drawing
$views='siblings','large','double','newborn','single','dead','record','founder','social'
if($Bodies){$views='actual','matched','large','double','pippa','balance','release','gale','middle'}
$digests=@{}
for($i=0;$i -lt $views.Count;$i++){
    $leaf='{0:d2}-{1}.png' -f ($i+1),$views[$i]
    $file=Get-Item -LiteralPath (Join-Path $report $leaf)
    if($file.LastWriteTimeUtc -lt $start){throw "Stale $leaf"}
    $hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $file.FullName).Hash
    if($digests.ContainsKey($hash)){throw "Identical sibling frames $leaf and $($digests[$hash])"}
    $digests[$hash]=$leaf
    $picture=[System.Drawing.Bitmap]::new($file.FullName)
    try{
        if($picture.Width -ne $Width -or $picture.Height -ne $Height){throw "Wrong dimensions for $leaf"}
        $scale=[Math]::Min(($Width-12)/1440.0,($Height-12)/810.0)
        $light=0
        for($y=95;$y -lt 680;$y+=4){
            for($x=60;$x -lt 1380;$x+=4){
                $c=$picture.GetPixel([int]($Width/2+($x-720)*$scale),[int]($Height/2+($y-405)*$scale))
                if($c.G -gt 180 -and $c.B -gt 145){$light++}
            }
        }
        if($light -lt 90){throw "Missing sibling panel content on $leaf"}
    }finally{$picture.Dispose()}
}
"PASS $line at $Width x $Height in $report"
