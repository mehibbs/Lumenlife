[CmdletBinding()]
param([string]$Windows,[string]$Baseline,[switch]$Bench,[string]$Tag='Packaged',[switch]$Wild,
    [switch]$Light,[switch]$Explorer,[switch]$Audio,[switch]$Measure,[switch]$ReversePair,[switch]$Showcase,[int]$Width=1920,[int]$Height=1080)
$ErrorActionPreference='Stop'
if($Audio -and !$Bench){throw 'Use -Audio for live benchmarks. VerifyAudio.ps1 measures the mix.'}
if($Measure -and (!$Explorer -or $Bench)){throw 'Use -Measure with -Explorer only'}
$root=Split-Path $PSScriptRoot -Parent
if(!$Windows){$Windows="$root\Saved\Package\Windows"}
if($Tag -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Use a simple tag'}
function Invoke-LumeCheck([string]$Build,[string]$Case,[string[]]$Flags,[string]$Marker){
    $exe=(Resolve-Path -LiteralPath "$Build\Lumenlife\Binaries\Win64\Lumenlife-Win64-Shipping.exe").Path
    $dest=(New-Item -ItemType Directory -Force -Path "$root\Saved\Checks\$Tag\$Case").FullName
    $log="$dest\Run.log"
    $soundFlag=if($Audio){'-MuteAudio'}else{'-NoSound'}
    $params=@('-RenderOffscreen','-windowed',$soundFlag,'-NoVSync','-NoSplash','-Unattended','-NoCrashDialog',
        '-ForceRes',"-ResX=$Width","-ResY=$Height",'-NoLoadingScreen','-NoScreenMessages',("-UserDir=`"$dest`""),("-abslog=`"$log`""))+$Flags
    if($Showcase){$params+='-LumeShowcase'}
    $start=[DateTime]::UtcNow
    $p=Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe -Parent) -ArgumentList $params -WindowStyle Hidden -PassThru
    if(!$p.WaitForExit(360000)){throw "Timeout in $Case ($($p.Id))"}
    if($p.ExitCode -ne 0){throw "$Case exited $($p.ExitCode)"}
    $files=@(Get-ChildItem -LiteralPath $dest -Recurse -File | Where-Object {$_.LastWriteTimeUtc -ge $start})
    if($Marker -eq 'timing'){
        $report=$files | Where-Object Name -eq 'Performance.txt' | Select-Object -First 1
        if(!$report){throw "Missing $Case report"}
        $line=Get-Content $report.FullName -Raw
        $line
        if($line -notmatch 'LUMEN_TIMING'){throw 'Invalid timing'}
    }else{
        $png=@($files | Where-Object Extension -eq '.png')
        $minimum=if($Case -eq 'Lesson'){10}elseif($Case -eq 'Watch'){32}elseif($Case -eq 'Civilisation'){22}elseif($Case -eq 'Opening'){26}else{15}
        if($Case -eq 'Watch' -and !($png | Where-Object Name -like 'LivingLight*.png')){throw 'Missing F8 photograph'}
        if($Case -eq 'Explorer'){
            $record=$files | Where-Object { $_.Name -eq 'Verified.txt' -and $_.Directory.Name -eq 'Explorer' } | Select-Object -First 1
            if(!$record){throw 'Missing Explorer verification record'}
            & "$PSScriptRoot/CheckExplorer.ps1" -Folder $record.DirectoryName -Since $start -Width $Width -Height $Height
            if($Measure){
                $timing=Get-Item -LiteralPath (Join-Path $record.DirectoryName 'Menu.csv')
                $samples=@(Import-Csv -LiteralPath $timing.FullName)
                if($timing.LastWriteTimeUtc -lt $start -or $samples.Count -ne 81){throw 'Missing menu timings'}
                foreach($name in 'first','open','filter','page','population'){
                    $expected=if($name -eq 'first'){1}else{20}
                    $times=@($samples | Where-Object { $_.view -eq $name -and $_.lives -eq '150000' } |
                        ForEach-Object {[double]$_.first_paint_ms} | Sort-Object)
                    if($times.Count -ne $expected -or $times[0] -le 0){throw "Incomplete $name timings"}
                    "PASS $name  $expected samples, p95 $($times[[Math]::Ceiling(.95*$expected)-1]) ms"
                }
            }
        }
        if($Case -eq 'Wild'){
            $minimum=23
            $record=$files | Where-Object Name -eq 'Verified.txt' | Select-Object -First 1
            if(!$record -or !(Select-String -LiteralPath $record.FullName -Pattern $Marker -Quiet)){throw 'Wild proof did not finish'}
            if(!(Select-String -LiteralPath $record.FullName -SimpleMatch -Pattern 'seed=709 world=3312381551 tide=3506400662 frames=23' -Quiet)){throw 'Wild replay diverged'}
            Get-Content -LiteralPath $record.FullName
        }
        if($png.Count -lt $minimum){throw "Missing $Case captures"}
        if((Test-Path $log) -and !(Select-String -LiteralPath $log -Pattern $Marker -Quiet)){throw "$Case completion missing"}
        "PASS $Case  $($png.Count) frames, exit 0"
    }
}
if($Bench){
    foreach($speed in 1,3,10){
        $flags=@('-LumeBench','-LumeLive',"-LumePace$speed")
        if($Baseline -and !$ReversePair){Invoke-LumeCheck $Baseline "Five$speed" $flags 'timing'}
        if($Wild){Invoke-LumeCheck $Windows "Wild$speed" $flags 'timing'}
        else{Invoke-LumeCheck $Windows "Six$speed" $flags 'timing'}
        if($Baseline -and $ReversePair){Invoke-LumeCheck $Baseline "Five$speed" $flags 'timing'}
    }
}elseif($Explorer){
    $arguments=@('-LumeProof','-LumeExplorer')
    if($Measure){$arguments+='-LumeMeasure'}
    Invoke-LumeCheck $Windows Explorer $arguments LUMEN_EXPLORER_DONE
}else{
    if($Light){
        Invoke-LumeCheck $Windows Crossing @('-LumeProof') LUMEN_PROOF_COMPLETE
        Invoke-LumeCheck $Windows Calm @('-LumeProof','-LumeCalm') LUMEN_PROOF_COMPLETE
        Invoke-LumeCheck $Windows Opening @('-LumeProof','-LumeBegin') LUMEN_FIRST_COMPLETE
    }
    if($Wild -or $Light){Invoke-LumeCheck $Windows Wild @('-LumeProof','-LumeWild') LUMEN_WILD_DONE}
    Invoke-LumeCheck $Windows Lesson @('-LumeProof','-LumeLesson') LUMEN_LESSON_DONE
    Invoke-LumeCheck $Windows Watch @('-LumeProof','-LumeWatch') LUMEN_WATCH_DONE
    Invoke-LumeCheck $Windows Civilisation @('-LumeProof','-LumeCiv') LUMEN_WEAVE_DONE
}
