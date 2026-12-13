# Profile a quiet and a busy sea at each speed in isolation.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Windows,
    [string]$Baseline,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag='SocialTiming',
    [ValidateRange(1,10)][int]$Pairs=1,
    [ValidateSet('0.25','1','3','10')][string[]]$Speeds=@('0.25','1','3','10'),
    [switch]$ReportOnly,[switch]$CheckNative,
    [switch]$ReversePair,[switch]$WatchLoad
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$rows=@()
$checks=@{}
# The two arms have similar populations and the same landscape at each load.
$seeds=@{quiet=91932;busy=91638}
function Test-OtherRender([int]$OwnId=0){
    $names='Lumenlife-Win64-Shipping','UnrealEditor-Cmd','ShaderCompileWorker','UnrealPak','cl','link'
    return @(Get-Process -Name $names -ErrorAction SilentlyContinue | Where-Object Id -ne $OwnId).Count -gt 0
}
if($CheckNative){
    $native=& "$root\Intermediate\Native\SocialMemory.exe" --bench $seeds.quiet $seeds.busy
    if($LASTEXITCODE -or $native.Count -ne 17){throw 'Run BuildCore.ps1 -Test to build the native checks'}
    $endpoints=$native | ConvertFrom-Csv
}
for($pair=1;$pair -le $Pairs;$pair++){
    foreach($speed in $Speeds){
        foreach($load in 'quiet','busy'){
            $reverse=($pair+([int]($load -eq 'quiet')))%2 -eq 0
            if($ReversePair){$reverse=!$reverse}
            foreach($order in 1,2){
                $social=($order -eq 2) -ne $reverse
                # The released 8.3 benchmark lacks a quarter-speed flag.
                $hostBuild=(!$social -and $Baseline -and $speed -ne '0.25')
                $which=if($social){'social'}elseif($hostBuild){'8.3'}else{'control'}
                $build=if($hostBuild){$Baseline}else{$Windows}
                $seed=$seeds[$load]
                $path="$root\Saved\Checks\$Tag\$pair-$load-$speed-$which"
                if(!$ReportOnly){
                    if(Test-Path -LiteralPath $path){throw "Use a new tag or -ReportOnly. $path already exists"}
                    $folder=New-Item -ItemType Directory -Path $path
                    $exe=(Resolve-Path -LiteralPath "$build\Lumenlife\Binaries\Win64\Lumenlife-Win64-Shipping.exe").Path
                    $flags=@('-LumeBench','-LumeLive',"-LumeSeed=$seed",'-NoSound','-NoVSync','-NoSplash','-RenderOffscreen',
                        '-ForceRes','-ResX=1920','-ResY=1080','-windowed','-Unattended','-NoCrashDialog','-NoLoadingScreen',
                        '-NoScreenMessages',('-UserDir="'+$folder.FullName+'"'))
                    if($social){$flags+='-LumeSocial'}
                    if($speed -eq '0.25'){$flags+='-LumeQuarter'}else{$flags+="-LumePace$speed"}
                    if($WatchLoad){
                        $limit=[DateTime]::UtcNow.AddMinutes(2)
                        while((Test-OtherRender) -and [DateTime]::UtcNow -lt $limit){Start-Sleep -Seconds 3}
                    }
                    $proc=Start-Process -FilePath $exe -ArgumentList $flags -WorkingDirectory (Split-Path $exe -Parent) -WindowStyle Hidden -PassThru
                    $limit=[DateTime]::UtcNow.AddMinutes(6)
                    $overlap=0
                    while(!$proc.WaitForExit(1000)){
                        if([DateTime]::UtcNow -ge $limit){throw "Benchmark timeout in $path"}
                        if($WatchLoad -and (Test-OtherRender $proc.Id)){$overlap++}
                    }
                    if($proc.ExitCode -ne 0){throw "Benchmark failed in $path"}
                    if($WatchLoad){Set-Content -LiteralPath "$path\Overlap.txt" -Encoding ascii -Value $overlap}
                }
                $report=Get-Content -LiteralPath "$path\Saved\Performance.txt" -Raw
                if(@(Import-Csv -LiteralPath "$path\Saved\Performance.csv").Count -ne 720){throw 'Missing intervals'}
                $pattern='^LUMEN_TIMING ([\d.]+) fps avg, p50 ([\d.]+) p95 ([\d.]+) p99 ([\d.]+) ms, >33ms (\d+) of 720 \| live ([\d.]+)x \| population (\d+)\.\.(\d+) \| tick (\d+) \| state (\d+) \| quality (\d+)% tier (\d+) \| tide (\d+) profile auto(?: \| memory (\d+))?\s*$'
                if($report -notmatch $pattern -or $Matches[6] -ne $speed -or [bool]$Matches[14] -ne $social){throw "Wrong rules or speed. $report"}
                $r=[pscustomobject][ordered]@{
                    pair=$pair;order=$order;scene=$load;seed=$seed;build=$which;speed=$speed
                    fps=$Matches[1];p50=$Matches[2];p95=$Matches[3];p99=$Matches[4];late=$Matches[5]
                    min=$Matches[7];max=$Matches[8];tick=$Matches[9];world=$Matches[10]
                    scale=$Matches[11];tier=$Matches[12];tide=$Matches[13];memory=$Matches[14]
                    otherJobs=if(Test-Path -LiteralPath "$path\Overlap.txt"){[int](Get-Content -LiteralPath "$path\Overlap.txt" -Raw)}else{$null}
                }
                if([int]$r.tick -ne (9600+216*[double]$speed)){throw "Unexpected tick in $path"}
                if($CheckNative){
                    $ref=@($endpoints | Where-Object { [int]$_.seed -eq $seed -and [int]$_.social -eq [int]$social -and $_.tick -eq $r.tick })
                    if($ref.Count -ne 1 -or $ref[0].world -ne $r.world -or $ref[0].tide -ne $r.tide -or
                       [uint32]$ref[0].memory -ne [uint32]$r.memory){throw "Native and Shipping states differ in $path"}
                }
                $key="$load-$speed-$which"
                if(!$checks.ContainsKey($key)){$checks[$key]=$r}
                foreach($field in 'min','max','tick','world','scale','tier','tide','memory'){
                    if($checks[$key].$field -ne $r.$field){throw "$field changed for $key"}
                }
                $rows+=$r
                "$pair $load $speed $which $report"
                $csv=($rows | ConvertTo-Csv) -join "`n"
                [IO.File]::WriteAllText("$root\Saved\Checks\$Tag.csv",$csv+"`n",[Text.Encoding]::ASCII)
            }
            if($rows[-1].scale -ne $rows[-2].scale -or $rows[-1].tier -ne $rows[-2].tier){throw 'Mismatched quality'}
        }
    }
}
"PASS $($rows.Count) Shipping runs, $($Speeds.Count) speeds, both loads and exact tick counts"
