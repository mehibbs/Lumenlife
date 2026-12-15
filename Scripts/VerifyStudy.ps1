# Exercise the real controls in an isolated profile. Forms and Taste save one player world each.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(Mandatory)][ValidateSet('Flow','Footing','Renewal','District','Blueprint','Forms','Tips','Meals','Taste')][string]$Study,
    [Parameter(ParameterSetName='Shipping')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine='C:\Program Files\Epic Games\UE_5.8',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Study',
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
$run=$Study+'-'+[guid]::NewGuid().ToString('N').Substring(0,10)
$dest=(New-Item -ItemType Directory -Path "$root\Saved\Checks\$Tag\$run").FullName
switch($Study){
    'Taste' {
        $report=Join-Path $dest 'Saved\TasteStudy'
        $expected='PASS TASTE'
        $names='Bram','Grain','Both','Confirm','Family','Save'
    }
    'Meals' {
        $report=Join-Path $dest 'Saved\MealStudy'
        $expected='PASS MEALS'
        $names='Home','Arrival','Lights','Grain','Gain','Diet','Family','Parent','Loss','Push','LastPush','Cap','Full','Earlier','Founder'
    }
    'Tips' {
        $report=Join-Path $dest 'Saved\TipStudy'
        $expected='PASS TIPS'
        $names='Reading','Split','Copy','Spread','Loss','Start','SplitTurn','Single','Muted','Half','Finish','Second','SecondEnd'
    }
    'Forms' {
        $report=Join-Path $dest 'Saved\FormsStudy'
        $expected='PASS FORMS'
        $names='Child','Held','Confirm','Bodies','Inherited','Neutral','Save','Released','Line'
    }
    'Blueprint' {
        $report=Join-Path $dest 'Saved\BlueprintStudy'
        $expected='PASS BLUEPRINT'
        $names='Menu','Before','Young','Miss','KitReach','Growth','Adult','Release','Matched','Inherited','Child','Uma','Bodies','Live'
    }
    'District' {
        $report=Join-Path $dest 'Saved\JourneyStudy'
        $expected='PASS DISTRICT'
        $names='Places','Local','Follow','Origin','Departure','Passage','Arrival','Shade','Reverse','Carry','Placed','Empty'
    }
    'Renewal' {
        $report=Join-Path $dest 'Saved\ShelterStudy'
        $expected='PASS RENEWAL'
        $names='History','Release','Earlier','Guest','Overhead','Broken','Child','Rejoin','Shade','Departure','Vacancy','Survivor'
    }
    'Flow' {
        $report=Join-Path $dest 'Saved\DriftStudy'
        $expected='PASS DRIFT'
        $names='Menu','Approach','Contact','Above','Copy','CopyEnd','OriginalEnd','NextSite','Guest','Both','Passage','Downstream'
    }
    'Footing' {
        $report=Join-Path $dest 'Saved\CrossingStudy'
        $expected='PASS FOOTING'
        $names='Menu','Start','Contact','Above','Copy','Route','Second','Arrival','Retreat','SameTime','Partial'
    }
}
$flags+=@('-LumeProof',('-Lume'+$Study+'Proof'),'-NoSound','-RenderOffscreen','-windowed','-NoVSync',
    '-NoSplash','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',
    '-ForceRes',"-ResX=$Width","-ResY=$Height",('-UserDir="'+$dest+'"'),('-abslog="'+$dest+'\'+$Study+'.log"'))
if($Large){$flags+=('-Lume'+$Study+'Large')}
$start=[DateTime]::UtcNow
$p=Start-Process -FilePath $exe -WorkingDirectory $working -ArgumentList $flags -WindowStyle Hidden -PassThru
"$Study PID $($p.Id) in $dest"
if(!$p.WaitForExit(360000)){throw "Timeout in $Study check, inspect PID $($p.Id)"}
if(Test-Path -LiteralPath "$report\Failure.txt"){throw (Get-Content -Raw -LiteralPath "$report\Failure.txt")}
if($p.ExitCode -ne 0){throw "$Study check exited $($p.ExitCode)"}
$record=Get-Item -LiteralPath "$report/Verified.txt"
if($record.LastWriteTimeUtc -lt $start -or (Get-Content -Raw $record.FullName) -cne $expected){
    throw "Incomplete $Study proof"
}
$saves=@(Get-ChildItem -LiteralPath $dest -Filter '*.lumen' -File -Recurse)
if(@(Get-ChildItem -LiteralPath $dest -Filter '*.lumen.part' -File -Recurse).Count){throw "Partial save in $Study proof"}
if($Study -eq 'Taste'){
    if($saves.Count -ne 1 -or $saves[0].Directory.Name -cne 'ProofWorlds135' -or
       $saves[0].Name -notlike 'Lumenlife-129Taste-71038-1002-32-*'){throw 'Wrong Two Lights save'}
    $json=Get-Content -Raw -LiteralPath $saves[0].FullName | ConvertFrom-Json
    if($json.schema -ne 129001 -or $json.rules -ne 112 -or $json.tick -ne 1002 -or
       $json.checksum -ne 1655843010 -or $json.tide -ne 2433341178 -or
       $json.blueprintHash -ne 1865759617 -or $json.tasteHash -ne 874508958){throw 'Incorrect meal checkpoint'}
}elseif($Study -eq 'Forms'){
    if($saves.Count -ne 1 -or $saves[0].Directory.Name -cne 'ProofWorlds135' -or
       $saves[0].Name -notlike 'Lumenlife-129Forms-71038-3857-47-*'){throw 'Wrong Forms save'}
    $json=Get-Content -Raw -LiteralPath $saves[0].FullName | ConvertFrom-Json
    if($json.schema -ne 129001 -or $json.rules -ne 110 -or $json.checksum -ne 980691589 -or
       $json.tide -ne 2441513576 -or $json.blueprintHash -ne 3923767216){throw 'Incorrect growth checkpoint'}
}elseif($saves.Count){throw "Unexpected save in $Study proof"}
Add-Type -AssemblyName System.Drawing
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
"PASS $($names.Count) views at $Width x $Height, matched $Study, switch and return in $report"
