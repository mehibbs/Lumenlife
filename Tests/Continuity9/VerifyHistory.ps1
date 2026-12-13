# Separate from VerifyPlaces. Requires an already compiled editor or package.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(ParameterSetName='Shipping')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine='C:\Program Files\Epic Games\UE_5.8',
    [ValidateRange(640,8192)][int]$Width=1920,[ValidateRange(480,8192)][int]$Height=1080
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if($Editor){
    $exe=(Resolve-Path -LiteralPath "$Engine/Engine/Binaries/Win64/UnrealEditor-Cmd.exe").Path
    $working=$root
    $flags=@(('"' + $root + '\Lumenlife.uproject"'),'-game','-NoLiveCoding','-NoP4','-ddc=InstalledNoZenLocalFallback')
}else{
    if(!$Windows){$Windows="$root/Saved/Package/Windows"}
    $exe=(Resolve-Path -LiteralPath "$Windows/Lumenlife/Binaries/Win64/Lumenlife-Win64-Shipping.exe").Path
    $working=Split-Path $exe -Parent
    $flags=@()
}
$run='Observer-'+[guid]::NewGuid().ToString('N').Substring(0,10)
$dest=(New-Item -ItemType Directory -Path "$root/Saved/Continuity9/$run").FullName
$report=Join-Path $dest 'Saved/Places'
$flags+=@('-LumeProof','-LumePlacesProof','-LumePlaceHistoryProof','-NoSound','-RenderOffscreen',
    '-windowed','-NoVSync','-NoSplash','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',
    '-ForceRes',"-ResX=$Width","-ResY=$Height",('-UserDir="'+$dest+'"'),('-abslog="'+$dest+'\History.log"'))
$start=[DateTime]::UtcNow
$process=Start-Process -FilePath $exe -WorkingDirectory $working -ArgumentList $flags -WindowStyle Hidden -PassThru
"History PID $($process.Id) in $dest"
if(!$process.WaitForExit(360000)){throw "Timeout during history test, inspect PID $($process.Id)"}
if(Test-Path -LiteralPath "$report/Failure.txt"){throw (Get-Content -Raw -LiteralPath "$report/Failure.txt")}
if($process.ExitCode){throw "History test exited $($process.ExitCode)"}
$proof=Get-Item -LiteralPath "$report/Verified.txt"
if($proof.LastWriteTimeUtc -lt $start -or (Get-Content -Raw -LiteralPath $proof.FullName) -cne
    'LUMEN_PLACE_HISTORY_DONE seed=709 tick=9600 world=2582052840 tide=2560111041 memory=1353585997 frames=8'){
    throw "Missing verification record in $report"
}
if(Get-ChildItem -LiteralPath $dest -Filter '*.lumen' -File -Recurse){throw 'History test wrote a save'}
Add-Type -AssemblyName System.Drawing
$names='Selected','Route','Before','Repair','Later','Vacancy','Changed','Era'
$images=Get-ChildItem -LiteralPath $report -Filter '*.png' -File
if($images.Count -ne 8 -or @($images | Get-FileHash | Select-Object -ExpandProperty Hash -Unique).Count -ne 8){
    throw 'Expected eight distinct images'
}
foreach($name in $names){
    $file=Get-Item -LiteralPath "$report/$name.png"
    if($file.LastWriteTimeUtc -lt $start){throw "Stale image $name"}
    $image=[System.Drawing.Bitmap]::new($file.FullName)
    try{
        if($image.Width -ne $Width -or $image.Height -ne $Height){throw "Wrong size for $name"}
    }finally{$image.Dispose()}
}
"PASS place history through both rules, changes, vacancy, new era and live restore. Inspect $report"
