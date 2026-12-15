# By default compile and check one small untimed fixture. Use -Measure only
# during an exclusive native run, from a host-visible PowerShell 7 session.
# -Measure -HeldOnly runs the two held-contact windows and their controls.
[CmdletBinding(DefaultParameterSetName='Prepare')]
param(
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag=('Build-'+[guid]::NewGuid().ToString('N')),
    [Parameter(ParameterSetName='Prepare')]
    [Parameter(ParameterSetName='Measure')]
    [ValidatePattern('^(HEAD|[0-9a-f]{40})$')][string]$Candidate='HEAD',
    [Parameter(Mandatory,ParameterSetName='Measure')][switch]$Measure,
    [Parameter(ParameterSetName='Measure')][switch]$HeldOnly,
    [Parameter(Mandatory,ParameterSetName='Report')][switch]$ReportOnly
)
. "$PSScriptRoot/../Performance97/Session.ps1"
$out="$root/Saved/Shore100A/Native/$Tag"
$checker="$PSScriptRoot/NativeCheck.cjs"
function Write-NativeReport {
    & node $checker $out
    if($LASTEXITCODE){throw "Native acceptance failed. See $out"}
}
if($ReportOnly){Write-NativeReport;return}

$reference='fb4f3cc089a2f5649204a9ba0d11eb055074f2b6'
$revision=git -C $root rev-parse --verify "$Candidate^{commit}"
if($LASTEXITCODE){throw 'Cannot resolve the candidate'}
$harness=git -C $root rev-parse HEAD
if($LASTEXITCODE){throw 'Cannot identify the harness'}
$out=(New-Item -ItemType Directory -Path $out).FullName
Write-Output "Native output $out"
# Export only C sources, includes and public headers. No checkout or shared
# library changes. Keep the two clean exports separate from the phase probe.
foreach($build in 'Reference','Candidate','Diagnostic'){
    $src=New-Item -ItemType Directory -Path "$out/$build"
    $archive=if($build -eq 'Reference'){"$out/Reference.tar"}else{"$out/Candidate.tar"}
    if($build -ne 'Diagnostic'){
        $sha=if($build -eq 'Reference'){$reference}else{$revision}
        $folder = if (git -C $root ls-tree --name-only $sha -- LumenCore) { "LumenCore" } else { "Bridge" }
        if ($LASTEXITCODE) { throw "Cannot identify core folder at $sha" }
        $paths = "$folder/LumenCore.c", "$folder/Core", "$folder/*.inc", "Source/ThirdParty/Lumen/*.h"
        & git -C $root archive --format=tar "--output=$archive" $sha -- @paths
        if($LASTEXITCODE){throw "Source export failed for $sha"}
    }
    & tar.exe -xf $archive -C $src.FullName
    if($LASTEXITCODE){throw "Source extraction failed for $build"}
}
$engine="$out/Diagnostic/$folder/Core/engine.c"
if((Get-Content -Raw -LiteralPath $engine).Contains('/* TEST:')){
    # Redirect this call only. Keep the engine's guard and the real function.
    Edit-Once $engine '/* TEST:after-contacts */' '#define materials_end paired_haul'
    Edit-Once $engine '/* TEST:after-haul */' '#undef materials_end'
}else{
    # Historical candidates predate the named sites.
    Edit-Once $engine 'if(s.materials.count)materials_end();' 'if(s.materials.count)paired_haul();'
}
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw 'Install MSVC Desktop C++ tools'}
$ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$ver"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
if(!$sdk){throw 'Install a Windows SDK'}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $out
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $flags='/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8'
    $cc="$vc/bin/Hostx64/x64/cl.exe"
    & $cc @flags /LD /IReference /DREFERENCE /FoNative97.obj /FeNative97.dll "$PSScriptRoot/NativeCore.c"
    if($LASTEXITCODE){throw 'Reference core failed to build'}
    & $cc @flags /LD /ICandidate /FoNative100.obj /FeNative100.dll "$PSScriptRoot/NativeCore.c"
    if($LASTEXITCODE){throw 'Candidate core failed to build'}
    & $cc @flags /IDiagnostic /FoNative.obj /FeNative.exe "$PSScriptRoot/Native.c" /link Native97.lib Native100.lib
    if($LASTEXITCODE){throw 'Native runner failed to build'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
& "$out/Native.exe" check
if($LASTEXITCODE){throw 'Untimed native fixture failed'}
& node $checker --self-test
if($LASTEXITCODE){throw 'Native report fixture failed'}
$info=[ordered]@{reference=$reference;candidate=$revision;harness=$harness;msvc=$ver;sdk=$sdk;
                 measure=[bool]$Measure;heldOnly=[bool]$HeldOnly;heldMethod=2}
$info | ConvertTo-Json | Set-Content -LiteralPath "$out/Build.json" -Encoding utf8
if(!$Measure){return}

function Test-NativeOverlap([int]$Own=0) {
    if(Test-Overlap $Own){return $true}
    $names='Compare','Match','Core','Geometry','Body','Study','Wild','Replay','Probe','Census','Follow',
           'Exact100','Timing','Native100','WorkingShore','ReedOutcomes'
    return @(Get-Process -Name $names -ErrorAction SilentlyContinue | Where-Object Id -ne $Own).Count -gt 0
}
if(!(Get-Process -Id 4 -ErrorAction SilentlyContinue)){throw 'Run with host-wide process visibility'}
Get-CimInstance Win32_Processor | Select-Object Name,NumberOfCores,NumberOfLogicalProcessors |
    ConvertTo-Json | Set-Content -LiteralPath "$out/CPU.json" -Encoding utf8
& powercfg.exe /getactivescheme | Set-Content -LiteralPath "$out/Power.txt" -Encoding utf8
if($LASTEXITCODE){throw 'Cannot read power profile'}
# Preserve every attempt. A collision repeats the selected block in full.
$operation=if($HeldOnly){'held'}else{'measure'}
foreach($attempt in 1..3){
    $until=[DateTime]::UtcNow.AddMinutes(2)
    while(Test-NativeOverlap){
        if([DateTime]::UtcNow -gt $until){throw 'A competing job is still active'}
        Start-Sleep -Seconds 2
    }
    $dir=(New-Item -ItemType Directory -Path "$out/Trial$attempt").FullName
    $job=Start-Process -FilePath "$out/Native.exe" -WorkingDirectory $dir -ArgumentList $operation -WindowStyle Hidden -PassThru -RedirectStandardError "$dir/Error.txt"
    $polls=$other=$ws=$privateBytes=0
    while(!$job.WaitForExit(1000)){
        $job.Refresh()
        if($job.HasExited){break}
        $ws=[Math]::Max([long]$ws,$job.PeakWorkingSet64)
        $privateBytes=[Math]::Max([long]$privateBytes,$job.PrivateMemorySize64)
        $polls++
        if(Test-NativeOverlap $job.Id){$other++}
    }
    [pscustomobject]@{attempt=$attempt;polls=$polls;overlap=$other;peakWS=$ws;maxPrivate=$privateBytes;exitCode=$job.ExitCode} |
        Export-Csv -LiteralPath "$out/NativeJobs.csv" -Append -UseQuotes Never
    if($job.ExitCode){throw "Trial $attempt failed. See $dir/Error.txt"}
    if(!$other){break}
}
Write-NativeReport
