# Serial only. Archive rows never enter the simulation.
[CmdletBinding()]
param(
    [ValidateSet('Smoke','Study','Development','Historical','Beds','FollowUp')][string]$Mode='Smoke',
    [switch]$Resume,[switch]$Use90
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/ShelterTiming/$Mode").FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    $bridge="$root/LumenCore"
    $extra=@()
    if($Mode -eq 'Historical' -or $Use90){
        $version=if($Mode -eq 'Historical'){'f1a418e66ffcdd33760a4d7a41c907e212ae7b90'}else{'01462fd131e6c21c08f9cbb4074c18f34710b4a2'}
        # Both historical sources predate the LumenCore folder.
        & git -C $root archive --format=zip --output="$dir/Source.zip" $version -- Bridge/Core Bridge/LumenCore.c 'Bridge/*.inc' Source/ThirdParty/Lumen
        if($LASTEXITCODE){throw "This replay requires commit $version"}
        Expand-Archive -LiteralPath Source.zip -DestinationPath Source -Force
        $bridge="$dir/Source/Bridge"
        if($Mode -eq 'Historical'){$extra+='/DHISTORICAL'}
    }
    if($Mode -eq 'FollowUp'){$extra+='/DFOLLOW_UP'}
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install MSVC Desktop C++ tools'}
    $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc="$vs\VC\Tools\MSVC\$ver"
    $kits="$pf\Windows Kits\10"
    $sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install Windows SDK'}
    $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
    $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
    Write-Host "Using MSVC $ver and SDK $sdk"
    $program=if($Mode -eq 'Beds'){'Beds'}else{'Trace'}
    & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/I$bridge" @extra /FoTrace.obj /FeTrace.exe "$PSScriptRoot/$program.c" /link /Brepro
    if($LASTEXITCODE){throw 'Trace compilation failed'}
    $key=(Get-FileHash -LiteralPath Trace.exe -Algorithm SHA256).Hash
    $parts=(New-Item -ItemType Directory -Force -Path $key).FullName
    $seeds=switch($Mode){
        'Smoke' {709,71003,71009}
        'Study' {91001..92024}
        'FollowUp' {91795,91925}
        'Beds' {71001..71048}
        default {709;71001..71048}
    }
    $rows=[Collections.Generic.List[string]]::new()
    foreach($seed in $seeds){
        $file="$parts/$seed.csv"
        if($Resume -and $Mode -ne 'FollowUp' -and (Test-Path -LiteralPath $file)){
            $part=@(Get-Content -LiteralPath $file)
        }else{
            $part=@(& ./Trace.exe $seed)
            if($LASTEXITCODE){throw "Trace failed for $seed"}
            $part | Set-Content -LiteralPath "$file.partial" -Encoding ascii
            Move-Item -LiteralPath "$file.partial" -Destination $file -Force
        }
        $expected=if($seed -eq 709 -or $Mode -eq 'Study' -or $Mode -eq 'Historical'){2}else{4}
        if($Mode -eq 'Historical' -and $seed -eq 709){$expected=1}
        if($part.Count -ne $expected+1){throw "Incomplete trace for $seed"}
        if(!$rows.Count){$rows.Add($part[0])}
        if($part[0] -cne $rows[0]){throw 'Header mismatch'}
        foreach($line in $part[1..$expected]){$rows.Add($line)}
        if($seed%32 -eq 0 -or $Mode -ne 'Study'){Write-Host "Traced $seed"}
    }
    [IO.File]::WriteAllText("$dir/Trace.csv",($rows -join "`n")+"`n",[Text.Encoding]::ASCII)
    if($Mode -eq 'FollowUp'){
        $visits=@(Get-Content Visits-91795.csv; Get-Content Visits-91925.csv | Select-Object -Skip 1)
        [IO.File]::WriteAllText("$dir/Visits.csv",($visits -join "`n")+"`n",[Text.Encoding]::ASCII)
    }
    & node "$PSScriptRoot/Check.cjs" $Mode
    if($LASTEXITCODE){throw "Replay validation failed for $Mode"}
}finally{
    Pop-Location
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
