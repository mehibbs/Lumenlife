# Fixtures and archive checks do not advance a sea. Pilot reads only the
# ordinary controls. Field is the paired study, separate from that census.
[CmdletBinding()]
param(
    [ValidateSet('Fixtures','Pilot','Report','Solver','Controls','Field','Summary','Check')][string]$Phase='Fixtures',
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag,
    [ValidateRange(1,2)][int]$Workers=2,
    [ValidateSet('All','Pilot','Development','Repeat')][string]$Block='All',
    [switch]$Verify
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if(!$Tag){$Tag=if($Phase -in 'Field','Summary'){'Field'}elseif($Phase -eq 'Check'){'Check'}else{'Pilot'}}
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore100F/$Tag").FullName
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    if($Phase -in 'Fixtures','Pilot','Solver','Field'){
        $pf=[Environment]::GetFolderPath('ProgramFilesX86')
        $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if(!$vs){throw 'Install MSVC Desktop C++'}
        $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
        $vc="$vs/VC/Tools/MSVC/$ver"
        $kits="$pf/Windows Kits/10"
        $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
            Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
        if(!$sdk){throw 'Install Windows SDK'}
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        Write-Host "MSVC $ver, Windows SDK $sdk"
        $programs=switch($Phase){
            'Field' {'Production','Field'}
            'Pilot' {'Reader'}
            'Solver' {'Solver'}
            'Fixtures' {'Reader','Production','Field','Solver'}
        }
        foreach($name in $programs){
            & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/Fo$name.obj" "/Fe$name.exe" "$PSScriptRoot/$name.c"
            if($LASTEXITCODE){throw "$name compilation failed"}
        }
        if($Phase -eq 'Solver'){
            & ./Solver.exe
            if($LASTEXITCODE){throw 'Frozen contact solver failed'}
        }elseif($Phase -ne 'Field'){
            & ./Reader.exe $Phase
            if($LASTEXITCODE){throw 'Reader failed'}
        }
    }
    if($Phase -in 'Fixtures','Pilot','Report','Solver'){
        & node "$PSScriptRoot/Report.cjs" $Phase
        if($LASTEXITCODE){throw 'Census check failed'}
    }
    if($Phase -in 'Fixtures','Controls'){
        & node "$PSScriptRoot/Compare.cjs" $Phase
        if($LASTEXITCODE){throw 'Comparison check failed'}
    }
    if($Phase -eq 'Field'){
        foreach($batch in 'Pilot','Development','Repeat'){
            $last=if($batch -eq 'Pilot'){71004}elseif($batch -eq 'Development'){71024}else{71048}
            if($Block -eq 'All' -or $Block -eq $batch){
                $first=if($batch -eq 'Pilot'){71001}elseif($batch -eq 'Development'){71005}else{71025}
                $first..$last | ForEach-Object -Parallel {
                    $ErrorActionPreference='Stop'
                    $seed=$_
                    $out=$using:dir
                    $check=@(& "$out/Production.exe" $seed)
                    if($LASTEXITCODE -or $check.Count -ne 9){throw "Production failed for $seed"}
                    [IO.File]::WriteAllLines("$out/$seed-native.csv",[string[]]$check,[Text.Encoding]::ASCII)
                    foreach($rules in 3,100){
                        $rows=@(& "$out/Field.exe" $seed $rules)
                        if($LASTEXITCODE -or $rows.Count -ne 5){throw "Survey failed for $seed rule $rules"}
                        [IO.File]::WriteAllLines("$out/$seed-$rules.csv",[string[]]$rows,[Text.Encoding]::ASCII)
                    }
                    Write-Output "Paired sea $seed"
                } -ThrottleLimit $Workers
            }
            & node "$PSScriptRoot/Gate.cjs" $last
            if($LASTEXITCODE){throw "Checkpoint verification failed at $last"}
            if($Block -eq $batch -and $batch -ne 'Repeat'){return}
        }
    }
    if($Phase -in 'Field','Summary','Check'){
        & node "$PSScriptRoot/Study.cjs" $Phase
        if($LASTEXITCODE){throw 'Field analysis failed'}
    }
    if($Verify){
        $files=switch($Phase){
            {$_ -in 'Field','Summary'} {'Field','Effects','Margins','Motion'}
            {$_ -in 'Pilot','Solver','Report'} {'Pilot'}
            default {throw 'Verification requires a completed field or ordinary census'}
        }
        foreach($name in $files){
            $archive=Get-Content -Raw -LiteralPath "$root/Notes/Data/10.0/Field/$name.csv"
            $generated=Get-Content -Raw -LiteralPath "$dir/$name.csv"
            if($archive.Replace("`r`n","`n") -cne $generated.Replace("`r`n","`n")){throw "Mismatch in $name.csv"}
            Write-Output "Matched $name.csv"
        }
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
