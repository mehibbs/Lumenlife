[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$run=[Guid]::NewGuid().ToString('N').Substring(0,12)
$out=(New-Item -ItemType Directory -Path "$root/Saved/LightMeals/$run").FullName
Write-Output "Light meals in Saved/LightMeals/$run"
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
    $cc="$vc/bin/Hostx64/x64/cl.exe"
    $flags='/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    Write-Output "MSVC $ver, Windows SDK $sdk"
    & $cc @flags /TC /std:c11 /W4 /FeContractC.exe "$PSScriptRoot/Contract.c"
    if($LASTEXITCODE){throw 'C11 contract compilation failed'}
    & ./ContractC.exe
    if($LASTEXITCODE){throw 'C11 contract failed'}
    & $cc @flags /TP /std:c++17 /EHsc /W4 /FeContractCpp.exe "$PSScriptRoot/Contract.c"
    if($LASTEXITCODE){throw 'C++17 contract compilation failed'}
    & ./ContractCpp.exe
    if($LASTEXITCODE){throw 'C++17 contract failed'}
    & $cc @flags /TC /std:c11 /LD /FeReference.dll "$root/Tests/FoodCatalogue/Reference.c"
    if($LASTEXITCODE){throw 'Reference compilation failed'}

    # Keep the game sources untouched. A successful placement or removal
    # can be invisible at both ends of a tick. Observe the operation itself.
    New-Item -ItemType Directory -Path Core | Out-Null
    Copy-Item -LiteralPath "$root/Bridge/LumenCore.c" -Destination .
    $code=Get-Content -Raw -LiteralPath "$root/Bridge/Core/engine.c"
    # Reuse the actual solitary block, from the debit through the receipt,
    # on disposable pre-contact copies. Only its input to gain can change.
    $begin='/* TEST:solo-begin */'
    $end='/* TEST:solo-end */'
    $offer='/* TEST:solo-offer */'
    $paid='/* TEST:solo-paid */'
    $last=-1
    foreach($site in $begin,$offer,$paid,$end){
        $position=$code.IndexOf($site)
        if($position -le $last -or $position -ne $code.LastIndexOf($site)){throw "Review solitary boundary $site"}
        $last=$position
    }
    $start=$code.IndexOf($begin)+$begin.Length
    $bite=$code.Substring($start,$code.IndexOf($end)-$start)
    $bite=$bite.Replace($offer,'const float ordinary=nutrition; nutrition=price(base,nutrition,partA,units,strength,&offered);')
    $bite=$bite.Replace($paid,'nutrition=ordinary;')
    Set-Content -LiteralPath Bite.inc -Value $bite -Encoding utf8
    $sites=[ordered]@{
        '/* TEST:before-light-search */'='attempt(type);'
        '/* TEST:light-generation */'='arrive(i);'
        '/* TEST:after-tide-birth */'='admit(slot(a),p?slot(p):-1);'
        '/* TEST:after-tide-remove */'='remove_actor(i,s.n-1);'
        '/* TEST:movement-charge */'='charge(slot(a),cost);'
        '/* TEST:before-lab-gain */'='if(!copying)'
        $begin='before_meal(slot(a),i);'
        $offer='const float ordinary=nutrition; nutrition=marker(nutrition);'
        $paid='nutrition=ordinary; paid(slot(a),i,nutrition,value);'
        '/* TEST:pair-consumed */'='depart(i,0);'
        'if(s.tick-p->birth>HZ*(p->type==2?112:86))p->type=0;'='if(s.tick-p->birth>HZ*(p->type==2?112:86)){if(p->type)depart(i,1);p->type=0;}'
    }
    foreach($site in $sites.Keys){
        if([regex]::Matches($code,[regex]::Escape($site)).Count -ne 1){throw "Review meal observer at $site"}
        $code=$code.Replace($site,$sites[$site])
    }
    Set-Content -LiteralPath Core/engine.c -Value $code -Encoding utf8 -NoNewline
    & $cc @flags /TC /std:c11 /I. "/I$root/Bridge" "/I$root/Bridge/Core" /FePilot.exe "$PSScriptRoot/Pilot.c" /link Reference.lib
    if($LASTEXITCODE){throw 'Meal pilot compilation failed'}
    & ./Pilot.exe
    if($LASTEXITCODE){throw 'Meal pilot failed'}

    $prior=Import-Csv -LiteralPath "$root/Notes/Data/11.0/Field/Growth/Audit.csv" |
        Where-Object {$_.rules -eq '110' -and $_.seed -in '71001','71038','71013' -and $_.tick -in '1920','9600'}
    $actual=Import-Csv -LiteralPath Stops.csv
    if($prior.Count -ne 6 -or $actual.Count -ne 6){throw 'Missing historical stops'}
    foreach($stop in $prior){
        $match=@($actual | Where-Object {$_.seed -eq $stop.seed -and $_.tick -eq $stop.tick})
        if($match.Count -ne 1){throw "Missing or duplicate stop $($stop.seed) at $($stop.tick)"}
        foreach($key in $match[0].PSObject.Properties.Name){
            if($match[0].$key -cne $stop.$key){throw "$($stop.seed) at $($stop.tick) mismatch in $key"}
        }
    }
    Write-Output 'PASS six rule 110 historical stops'
    & node "$PSScriptRoot/Check.cjs"
    if($LASTEXITCODE){throw 'Independent meal verification failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
