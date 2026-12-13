# Verify Esc, preview, rollback and cross-session persistence without touching player preferences.
[CmdletBinding(DefaultParameterSetName='Shipping')]
param(
    [Parameter(ParameterSetName='Shipping')][string]$Windows,
    [Parameter(Mandatory,ParameterSetName='Editor')][switch]$Editor,
    [Parameter(ParameterSetName='Editor')][string]$Engine='C:\Program Files\Epic Games\UE_5.8'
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
$run='Display-'+[guid]::NewGuid().ToString('N').Substring(0,10)
$dest=(New-Item -ItemType Directory -Path "$root\Saved\Checks\$run").FullName
New-Item -ItemType File -Path "$dest\DisplayTest.marker" | Out-Null
$flags+=@('-LumeProof','-LumeWild','-LumeDisplayProof','-NoSound','-RenderOffscreen','-NoVSync',
    '-NoSplash','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',('-UserDir="'+$dest+'"'))
$size=@('-windowed','-ForceRes','-ResX=1280','-ResY=720')
function Invoke-DisplayCheck([string]$Phase,[string]$Expected,[string[]]$Options){
    $params=$flags+$Options+@('-abslog="'+$dest+'\'+$Phase+'.log"')
    $p=Start-Process -FilePath $exe -WorkingDirectory $working -ArgumentList $params -WindowStyle Hidden -PassThru
    "$Phase PID $($p.Id) in $dest"
    if(!$p.WaitForExit(240000)){throw "Timeout in $Phase, inspect PID $($p.Id)"}
    if(Test-Path -LiteralPath "$dest\Failure.txt"){throw (Get-Content -Raw -LiteralPath "$dest\Failure.txt")}
    if($p.ExitCode -ne 0){throw "$Phase exited $($p.ExitCode)"}
    if(!(Test-Path -LiteralPath "$dest\$Phase.txt")){throw "Missing $Phase result. See $dest\$Phase.log"}
    if((Get-Content -Raw -LiteralPath "$dest\$Phase.txt") -cne $Expected){throw "Wrong size in $Phase"}
    $ini=@(Get-ChildItem -LiteralPath "$dest\Saved\Config" -Recurse -File -Filter GameUserSettings.ini)
    if($ini.Count -ne 1){throw 'Missing or ambiguous user settings'}
    $prefs=(Get-Content -Raw -LiteralPath $ini[0].FullName) -split '\[Lumenlife\.Display\]\s*'
    if($prefs.Count -ne 2 -or ($prefs[1] -split '\[')[0] -notmatch '(?m)^Width=1024\r?$' -or
        ($prefs[1] -split '\[')[0] -notmatch '(?m)^Height=576\r?$'){throw "Preference changed in $Phase"}
}
Invoke-DisplayCheck Keep '1024 x 576' ($size+@('-LumeSeed=709'))
Invoke-DisplayCheck Override '1280 x 720' ($size+@('-DisplayOverride'))
Invoke-DisplayCheck Reload '1024 x 576' @('-DisplayReload','-LumeSeed=101')
if(Get-ChildItem -LiteralPath $dest -Filter '*.lumen' -File -Recurse){throw 'Display check wrote a world save'}
Add-Type -AssemblyName System.Drawing
foreach($view in 'Menu','Preview'){
    $image=[System.Drawing.Bitmap]::new("$dest\$view.png")
    try{
        $expected=if($view -eq 'Menu'){'1280 x 720'}else{'1024 x 576'}
        if("$($image.Width) x $($image.Height)" -ne $expected){throw "Wrong size for $view"}
    }finally{$image.Dispose()}
}
'Display checks passed for preview, cancel, timeout, keep, launch override and a new sea.'
