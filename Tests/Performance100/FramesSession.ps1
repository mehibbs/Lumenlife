# One serial launch per user directory. Keep the 9.7 build and runner intact.
$reference96='296d42d5dc3aa7a038fa52bf823f3693fd3efcbe1b0be0fd8a1c299a597d33d9'
function Get-FrameBinary([string]$Folder){
    $exe=Join-Path $Folder 'Lumenlife/Binaries/Win64/Lumenlife-Win64-Shipping.exe'
    (Resolve-Path -LiteralPath $exe).Path
}
function New-FrameEndpoints([string]$Out,[switch]$Body){
    # Build the untimed reader from this checkout before the first pair.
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
    try {
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$Out/FramesNative.obj" "/Fe$Out/FramesNative.exe" "$PSScriptRoot/FramesNative.c"
        if($LASTEXITCODE){throw 'Frame endpoint reader build failed'}
    } finally {
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
    }
    $readerArgs=@()
    if($Body){$readerArgs+='body'}
    & "$Out/FramesNative.exe" @readerArgs > "$Out/Endpoints.csv"
    if($LASTEXITCODE){throw 'Frame endpoint replay failed'}
}
function Test-FrameOverlap([int]$Own=0){
    $names='System','Lumenlife-Win64-Shipping','Lumenlife','UnrealEditor-Cmd','UnrealEditor','ShaderCompileWorker',
        'UnrealPak','cl','link','clang','MSBuild','UnrealBuildTool','ffmpeg','Survey','Native','Profile97',
        'Plain97','Plain100*','Profile100*','Native100*','FramesNative','Endpoints','Field','Study','Encounters',
        'Compare','Compare100*','ShoreCore','ReedOutcomes','WorkingShore','Census','Wild','Hunt'
    $visible=@(Get-Process -Name $names -ErrorAction SilentlyContinue)
    if('System' -notin $visible.ProcessName){throw 'Run on a Windows host with process visibility'}
    return @($visible | Where-Object {$_.ProcessName -ne 'System' -and $_.Id -ne $Own}).Count -gt 0
}
function Wait-FrameSlot {
    $until=[DateTime]::UtcNow.AddMinutes(2)
    while(Test-FrameOverlap){
        if([DateTime]::UtcNow -gt $until){throw 'Competing job still active'}
        Start-Sleep -Seconds 2
    }
}
function Invoke-FrameTrial($Run,[string]$Dir,[string]$Exe,[string]$Digest){
    Wait-FrameSlot
    $path=(New-Item -ItemType Directory -Path $Dir).FullName
    $flags=@('-RenderOffscreen','-NoVSync','-NoSplash','-ForceRes','-ResX=1920','-ResY=1080','-windowed',
        '-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages','-NoSound',('-UserDir="'+$path+'"'))
    $flags+=$Run.options.Split(' ')
    $job=Start-Process -FilePath $Exe -WorkingDirectory (Split-Path $Exe -Parent) -WindowStyle Hidden -PassThru -ArgumentList $flags
    $until=[DateTime]::UtcNow.AddMinutes(6)
    $samples=$other=$ws=$privateBytes=0
    while(!$job.WaitForExit(1000)){
        if([DateTime]::UtcNow -gt $until){throw "Timeout, inspect PID $($job.Id)"}
        $job.Refresh()
        if($job.HasExited){break}
        $ws=[Math]::Max([long]$ws,$job.PeakWorkingSet64)
        $privateBytes=[Math]::Max([long]$privateBytes,$job.PrivateMemorySize64)
        $samples++
        if(Test-FrameOverlap $job.Id){$other++}
    }
    if($job.ExitCode -ne 0){throw "Exit $($job.ExitCode) in $path"}
    if(!$samples){throw "No in-process samples in $path"}
    $samples++
    if(Test-FrameOverlap){$other++}
    [pscustomobject]@{
        build=$Run.build;sha256=$Digest;options=$Run.options
        polls=$samples;overlap=$other;peakWS=$ws;maxPrivate=$privateBytes
    } | Export-Csv -LiteralPath "$path/Load.csv" -UseQuotes Never
}
