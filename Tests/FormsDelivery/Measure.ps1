function Test-DeliveryOverlap([int]$Own=0){
    if(Test-FrameOverlap $Own){return $true}
    $extra='LiveNative','Replay','Plain','Smoke','Native*','Blueprint*','*110','Windows107','Dense107',
        'Poses107','Stages107','Clock107','Probe107','Routes','Settlement','JourneyStudy','Footprint',
        'Reader','Audit','Growth','Controls','CheckBlueprint','Catalogue','ShaderCompileWorker*','UnrealTraceServer-Cmd'
    return @(Get-Process -Name $extra -ErrorAction SilentlyContinue | Where-Object Id -ne $Own).Count -gt 0
}
function Wait-DeliverySlot {
    $until=[DateTime]::UtcNow.AddMinutes(2)
    while(Test-DeliveryOverlap){
        if([DateTime]::UtcNow -gt $until){throw 'Competing job still active'}
        Start-Sleep -Seconds 2
    }
}
function Get-DeliveryPower {
    $text=(& powercfg.exe /getactivescheme) -join ' '
    if($LASTEXITCODE -or $text -notmatch '[0-9a-f]{8}-(?:[0-9a-f]{4}-){3}[0-9a-f]{12}'){throw 'Cannot verify power scheme'}
    Add-Type -AssemblyName System.Windows.Forms
    $line=[System.Windows.Forms.SystemInformation]::PowerStatus.PowerLineStatus
    return "$($Matches[0])/$line"
}
function Get-DeliveryHost {
    $cpu=Get-CimInstance Win32_Processor | Select-Object -ExpandProperty Name
    $gpu=Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion
    [ordered]@{os=[Environment]::OSVersion.VersionString;processor=$cpu;video=@($gpu);
        memory=(Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory;power=Get-DeliveryPower}
}
function Invoke-DeliveryTrial($Job,[string]$Folder,[string]$Exe,[string]$Digest,[int]$Sequence,[int]$Attempt,[string]$Power){
    Wait-DeliverySlot
    if((Get-DeliveryPower) -cne $Power){throw 'Power source or plan changed'}
    if((Get-FileHash -LiteralPath $Exe).Hash -ne $Digest){throw 'Shipping executable changed'}
    $dir=(New-Item -ItemType Directory -Path "$Folder/$($Job.id)-$Attempt").FullName
    $flags=@('-RenderOffscreen','-NoVSync','-NoSplash','-ForceRes','-ResX=1920','-ResY=1080','-windowed',
        '-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages','-NoSound',('-UserDir="'+$dir+'"'))
    $flags+=$Job.options.Split(' ')
    $start=[DateTime]::UtcNow
    $process=Start-Process -FilePath $Exe -WorkingDirectory (Split-Path $Exe -Parent) -WindowStyle Hidden -PassThru -ArgumentList $flags
    $until=$start.AddMinutes(8)
    $polls=$overlap=$ws=$privateBytes=0
    while(!$process.WaitForExit(1000)){
        if([DateTime]::UtcNow -gt $until){throw "Timeout. Inspect process $($process.Id) before resuming the queue."}
        $process.Refresh()
        if($process.HasExited){break}
        $ws=[Math]::Max([long]$ws,$process.PeakWorkingSet64)
        $privateBytes=[Math]::Max([long]$privateBytes,$process.PrivateMemorySize64)
        $polls++
        if(Test-DeliveryOverlap $process.Id){$overlap++}
    }
    $process.WaitForExit()
    $polls++
    if(Test-DeliveryOverlap){$overlap++}
    $report=[ordered]@{id=$Job.id;attempt=$Attempt;sequence=$Sequence;options=$Job.options;sha256=$Digest;
        polls=$polls;overlap=$overlap;peakWS=$ws;maxPrivate=$privateBytes;exitCode=$process.ExitCode;
        utc=$start.ToString('o');power=$Power;endPower=Get-DeliveryPower;files=[ordered]@{}}
    $names=if($Job.id.StartsWith('F')){'Performance.csv','Performance.txt'}else{'LiveState.csv','LiveFrames.csv','LiveDone.txt'}
    foreach($name in $names){
        $file="$dir/Saved/$name"
        if(Test-Path -LiteralPath $file -PathType Leaf){$report.files[$name]=(Get-FileHash -LiteralPath $file).Hash}
    }
    $report | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath "$dir/Load.json"
    if($process.ExitCode -ne 0 -or $report.files.Count -ne $names.Count -or $polls -lt 2 -or !$ws -or !$privateBytes){
        throw "Missing capture, process failure or incomplete monitor in $dir"
    }
    if($Power -cne $report.endPower){throw "Power changed during $dir"}
    return $overlap
}

function Invoke-DeliverySchedule([string]$Kind,[string]$Out,[string]$Exe,[string]$Digest){
    $jobs=(Get-Content -LiteralPath "$Out/Plan.json" -Raw | ConvertFrom-Json).$Kind
    $size=if($Kind -eq 'Frames'){2}else{1}
    $folder=(New-Item -ItemType Directory -Path "$Out/$Kind").FullName
    $hostInfo=Get-DeliveryHost
    $hostInfo | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$folder/Host.json"
    $sequence=0
    for($i=0;$i -lt $jobs.Count;$i+=$size){
        foreach($attempt in 1..3){
            $overlap=0
            for($j=$i;$j -lt $i+$size;$j++){
                $job=$jobs[$j]
                Write-Host "Launching $($job.id)-$attempt of $($jobs.Count) scheduled $Kind trials"
                $sequence++
                $overlap+=Invoke-DeliveryTrial $job $folder $Exe $Digest $sequence $attempt $hostInfo.power
                if($Kind -eq 'Frames'){
                    # Stop on a broken endpoint before measuring any more games.
                    & node "$PSScriptRoot/Report.cjs" sample $Out $job.id $attempt
                    if($LASTEXITCODE){throw "Invalid frame capture at $($job.id)-$attempt"}
                }else{
                    $states=@(Import-Csv -LiteralPath "$folder/$($job.id)-$attempt/Saved/LiveState.csv")
                    if($states.Count -ne 3 -or $states[-1].event -cne 'finish' -or
                       $states[-1].rule -ne '110' -or $states[-1].seed -ne '91638'){
                        throw "Wrong live endpoint at $($job.id)-$attempt"
                    }
                }
            }
            if(!$overlap){break}
            if($attempt -eq 3){throw "Three contaminated attempts at $($jobs[$i].id). All raw files retained."}
            Write-Warning "Overlap. Repeating the entire $size-launch unit."
        }
    }
}

# This pass is outside all measurement windows. One independent native
# trace per distinct last tick suffices, including for rejected attempts.
function New-DeliveryReplays([string]$Out,$Seal){
    $candidate=$Seal.candidate
    $reader="$candidate/Saved/BlueprintPerformance/$($Seal.nativeTag)/Bin/Reader110.exe"
    $archive=(New-Item -ItemType Directory -Path "$Out/Native").FullName
    $done=@{}
    foreach($trial in Get-ChildItem -LiteralPath "$Out/Live" -Directory){
        $states=@(Import-Csv -LiteralPath "$($trial.FullName)/Saved/LiveState.csv")
        $last=[int]$states[-1].tick
        if($last -le 9600 -or $last -gt 116080){throw "Invalid replay endpoint $last"}
        $file="$archive/Live-91638-110-$last.csv"
        if(!$done.ContainsKey($last)){
            Wait-DeliverySlot
            if((Get-FileHash -LiteralPath $reader).Hash -cne $Seal.native.reader){throw 'Native reader changed'}
            & $reader 91638 110 9600 $last > $file
            if($LASTEXITCODE){throw "Independent native replay failed at $last"}
            & node "$candidate/Tests/BlueprintPerformance/Check.cjs" $archive Live 91638 $last
            if($LASTEXITCODE){throw "Reader failed native checkpoints at $last"}
            $done[$last]=(Get-FileHash -LiteralPath $file).Hash
        }
        Copy-Item -LiteralPath $file -Destination "$($trial.FullName)/Native.csv"
        Set-Content -LiteralPath "$($trial.FullName)/Native.sha256" -Value $done[$last]
    }
}
