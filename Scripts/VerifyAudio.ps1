# Capture the standalone game's main submix, independently of silent image proofs.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(ParameterSetName='Shipping')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine='C:\Program Files\Epic Games\UE_5.8',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Audio',
    [int]$Width=1920,[int]$Height=1080,
    [switch]$Calm
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$node=(Get-Command node -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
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
# Never accept an older capture if a subsequent run fails before first frame.
$run='Audio-'+[guid]::NewGuid().ToString('N').Substring(0,10)
$dest=(New-Item -ItemType Directory -Path "$root\Saved\Checks\$Tag\$run").FullName
$report=Join-Path $dest 'Saved\AudioProof'
$flags+=@('-LumeAudioProof','-LumeSeed=709','-MuteAudio','-RenderOffscreen','-windowed','-NoVSync',
    '-NoSplash','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',
    '-ForceRes',"-ResX=$Width","-ResY=$Height",('-UserDir="'+$dest+'"'),('-abslog="'+$dest+'\Audio.log"'))
if($Calm){$flags+='-LumeCalm'}
$start=[DateTime]::UtcNow
$p=Start-Process -FilePath $exe -WorkingDirectory $working -ArgumentList $flags -WindowStyle Hidden -PassThru
"Audio proof PID $($p.Id) in $dest"
if(!$p.WaitForExit(300000)){throw "Audio proof timed out, inspect PID $($p.Id) in $dest"}
if(Test-Path -LiteralPath "$report\Failure.txt"){throw (Get-Content -Raw -LiteralPath "$report\Failure.txt")}
if($p.ExitCode -ne 0){throw "Audio proof exited $($p.ExitCode)"}
foreach($leaf in 'Mix.wav','Mix.png','Sections.csv','Assets.csv','Verified.txt'){
    $file=Get-Item -LiteralPath (Join-Path $report $leaf)
    if($file.Length -le 0 -or $file.LastWriteTimeUtc -lt $start){throw "Stale or empty $leaf"}
}
if(Get-ChildItem -LiteralPath $dest -Filter '*.lumen' -Recurse -File){throw 'Audio proof created a world save'}
Add-Type -AssemblyName System.Drawing
$png=[System.Drawing.Bitmap]::new("$report\Mix.png")
try{
    if($png.Width -ne $Width -or $png.Height -ne $Height){throw 'Wrong mix panel capture dimensions'}
}finally{$png.Dispose()}
& $node "$root\Tests\Audio.cjs" $report
if($LASTEXITCODE){throw 'Audio proof failed its independent checks'}
"PASS game output and F9 capture in $report"
