# One native context per process. Timings run separately from the survey.
[CmdletBinding()]
param(
    [ValidateRange(1,5)][int]$Workers=2,
    [ValidateRange(1,2147483647)][int]$First=71001,
    [ValidateRange(1,4096)][int]$Count=48,
    [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag='Field',
    [switch]$Smoke,[switch]$Timing,[switch]$ReportOnly,[switch]$Resume
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if($Smoke){$First=71001;$Count=2;$Tag+='-Smoke'}
$last=[long]$First+$Count-1
if($last -gt [int]::MaxValue){throw 'Seed range overflow'}
$dir=(New-Item -ItemType Directory -Force -Path "$root\Saved\Social\$Tag").FullName
if(!$ReportOnly -and !$Resume){
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $finder=Join-Path $pf 'Microsoft Visual Studio\Installer\vswhere.exe'
    $vs=& $finder -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install the MSVC Desktop C++ tools'}
    $ver=(Get-Content (Join-Path $vs 'VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt') -Raw).Trim()
    $vc=Join-Path $vs "VC\Tools\MSVC\$ver"
    $kits=Join-Path $pf 'Windows Kits\10'
    $sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} |
        Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install a Windows SDK'}
    $oldInc=$env:INCLUDE
    $oldLib=$env:LIB
    try {
        $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
        $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
        foreach($program in 'Native','Survey'){
            if($Timing -and $program -eq 'Survey'){continue}
            $flags=@()
            if($program -eq 'Native'){$flags+='/DNATIVE_TIMING'}
            & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 @flags "/Fo$dir\$program.obj" "/Fe$dir\$program.exe" "$PSScriptRoot\Survey.c"
            if($LASTEXITCODE){throw "Compilation failed for $program"}
        }
    } finally {
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
    }
}
if(!$ReportOnly){
    if($Timing){
        $times=@(& "$dir\Native.exe")
        if($LASTEXITCODE -or $times.Count -ne 81){throw 'Timing failed'}
        [IO.File]::WriteAllText("$dir\Timing.csv",($times -join "`n")+"`n",[Text.Encoding]::ASCII)
    }else{
        $checksum=(Get-FileHash -Algorithm SHA256 -LiteralPath "$dir\Survey.exe").Hash
        $parts=(New-Item -ItemType Directory -Force -Path "$dir\$checksum").FullName
        $reuse=$Resume.IsPresent
        $runs=@($First..$last | ForEach-Object -Parallel {
            $ErrorActionPreference='Stop'
            $seed=$_
            foreach($arm in 0,1){
                $file="$using:parts\$seed-$arm.csv"
                if($using:reuse -and (Test-Path -LiteralPath $file)){
                    $rows=@(Get-Content -LiteralPath $file)
                    if($rows.Count -ne 5){throw "Incomplete partial record $file"}
                }else{
                    $rows=@(& "$using:dir\Survey.exe" $seed $arm)
                    if($LASTEXITCODE -or $rows.Count -ne 5){throw "Failed survey $seed arm $arm"}
                    $rows | Set-Content -Encoding ascii -LiteralPath "$file.partial"
                    Move-Item -LiteralPath "$file.partial" -Destination $file -Force
                }
                # Independent production checks at both ends of the seed range.
                if($seed -eq $using:First -or $seed -eq $using:last){
                    $clean=@(& "$using:dir\Native.exe" $seed $arm)
                    if($LASTEXITCODE -or $clean.Count -ne 4){throw "Reference failed $seed arm $arm"}
                    for($i=0;$i -lt 4;$i++){
                        $state=($rows[1+$i].Split(',')[2..5] -join ',')
                        if($state -cne $clean[$i]){throw "Reference mismatch $seed arm $arm at $state"}
                    }
                }
                [pscustomobject]@{Seed=$seed;Arm=$arm;Header=$rows[0];Data=$rows[1..4]}
            }
            if($using:Count -le 48 -or $seed%32 -eq 0){Write-Host "Completed pair $seed"}
        } -ThrottleLimit $Workers)
        if($runs.Count -ne 2*$Count){throw 'Missing sea'}
        $runs=$runs | Sort-Object Seed,Arm
        if(@($runs.Header | Select-Object -Unique).Count -ne 1){throw 'Inconsistent survey fields'}
        $rows=@($runs[0].Header; $runs | ForEach-Object { $_.Data })
        [IO.File]::WriteAllText("$dir\Field.csv",($rows -join "`n")+"`n",[Text.Encoding]::ASCII)
    }
}
if($Timing){node "$PSScriptRoot\Report.cjs" $dir timing}
else{node "$PSScriptRoot\Report.cjs" $dir $First $Count}
if($LASTEXITCODE){throw 'Verification failed'}
Write-Host "Checked results in $dir"
