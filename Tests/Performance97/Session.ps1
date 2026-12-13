# Run one measured job at a time. Leave failed trials and saves in place.
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../..").Path
function Test-Overlap([int]$Own=0) {
    $jobs='Lumenlife-Win64-Shipping','Lumenlife','UnrealEditor-Cmd','UnrealEditor','ShaderCompileWorker',
          'UnrealPak','cl','link','clang','MSBuild','UnrealBuildTool','ffmpeg','Survey','Native','Profile97','Plain97'
    return @(Get-Process -Name $jobs -ErrorAction SilentlyContinue | Where-Object Id -ne $Own).Count -gt 0
}
function Invoke-Trial([string]$Exe,[string]$Dir,[string[]]$Flags,[switch]$Native) {
    $until=[DateTime]::UtcNow.AddMinutes(2)
    while(Test-Overlap){
        if([DateTime]::UtcNow -gt $until){throw 'Other job still active'}
        Start-Sleep -Seconds 2
    }
    $path=(New-Item -ItemType Directory -Path $Dir).FullName
    $options=if($Native){@{RedirectStandardOutput="$path/Output.csv"}}else{@{ArgumentList=$Flags}}
    $job=Start-Process -FilePath $Exe -WorkingDirectory (Split-Path $Exe -Parent) -WindowStyle Hidden -PassThru @options
    $until=[DateTime]::UtcNow.AddMinutes(6)
    $samples=$other=$ws=$privateBytes=0
    while(!$job.WaitForExit(1000)){
        if([DateTime]::UtcNow -gt $until){throw "Timeout, inspect PID $($job.Id)"}
        $job.Refresh()
        if($job.HasExited){break}
        $ws=[Math]::Max([long]$ws,$job.PeakWorkingSet64)
        $privateBytes=[Math]::Max([long]$privateBytes,$job.PrivateMemorySize64)
        $samples++
        if(Test-Overlap $job.Id){$other++}
    }
    if($job.ExitCode -ne 0){throw "Exit $($job.ExitCode) in $path"}
    $record=[pscustomobject]@{polls=$samples;overlap=$other;peakWS=$ws;maxPrivate=$privateBytes}
    $record | Export-Csv -LiteralPath "$path/Load.csv" -UseQuotes Never
    return $record
}
function Invoke-Sea([string]$Windows,[string]$Dir,[string[]]$Options,[bool]$Mixer=$false) {
    $exe=(Resolve-Path -LiteralPath "$Windows/Lumenlife/Binaries/Win64/Lumenlife-Win64-Shipping.exe").Path
    $flags=@('-RenderOffscreen','-NoVSync','-NoSplash','-ForceRes','-ResX=1920','-ResY=1080','-windowed',
        '-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages',('-UserDir="'+$Dir+'"'))
    $flags+=if($Mixer){'-MuteAudio'}else{'-NoSound'}
    Invoke-Trial $exe $Dir ($flags+$Options)
}

# Anchors fail closed on a different source revision. Only change a copy.
function Edit-Once([string]$File,[string]$Match,[string]$Replacement) {
    $content=[IO.File]::ReadAllText($File)
    if($content.IndexOf($Match,[StringComparison]::Ordinal) -lt 0 -or
       $content.IndexOf($Match,[StringComparison]::Ordinal) -ne $content.LastIndexOf($Match,[StringComparison]::Ordinal)){
        throw "Expected exactly one $Match in $File"
    }
    [IO.File]::WriteAllText($File,$content.Replace($Match,$Replacement))
}
