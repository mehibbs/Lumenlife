# Reuse the two 9.0 development blocks. One native process at a time.
[CmdletBinding()]
param([switch]$Smoke,[switch]$ReportOnly,[switch]$Check,[switch]$Resume)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$tag=if($Smoke){'Transmission-smoke'}else{'Transmission'}
$dir=(New-Item -ItemType Directory -Force -Path "$root\Saved\$tag").FullName
$last=if($Smoke){71001}else{71048}
Push-Location -LiteralPath $dir
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
try {
    if(!$ReportOnly){
        $pf=[Environment]::GetFolderPath('ProgramFilesX86')
        $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if(!$vs){throw 'Install the MSVC Desktop C++ tools'}
        $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
        $vc="$vs\VC\Tools\MSVC\$ver"
        $kits=Join-Path $pf 'Windows Kits\10'
        $sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} |
            Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
        if(!$sdk){throw 'Install a Windows SDK'}
        $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
        $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
        Write-Host "MSVC $ver, Windows SDK $sdk"
        & node "$PSScriptRoot/Prepare.cjs"
        if($LASTEXITCODE){throw 'Scratch instrumentation failed'}
        & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoStudy.obj /FeStudy.exe src/Tests/Transmission/Study.c
        if($LASTEXITCODE){throw 'Compilation failed'}
        if($Smoke){
            Copy-Item -LiteralPath "$PSScriptRoot/History.c" -Destination src/Tests/Transmission
            & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoHistory.obj /FeHistory.exe src/Tests/Transmission/History.c
            if($LASTEXITCODE){throw 'History compilation failed'}
            & ./History.exe
            if($LASTEXITCODE){throw 'Archived light replay failed'}
            & "$vc\bin\Hostx64\x64\cl.exe" /nologo /std:c++17 /O2 /fp:strict /EHsc /MD /utf-8 /FoMap.obj /FeMap.exe "$PSScriptRoot/Map.cpp"
            if($LASTEXITCODE){throw 'Map compilation failed'}
            & ./Map.exe
            if($LASTEXITCODE){throw 'Map check failed'}
        }
        $hashes=Get-ChildItem -Recurse -File -LiteralPath src | Sort-Object FullName | Get-FileHash | Select-Object -ExpandProperty Hash
        $signature="$ver $sdk "+($hashes -join ' ')
        foreach($seed in 71001..$last){
            foreach($mode in 0,1){
                $stamp="$seed-$mode.ok"
                if($Resume -and (Test-Path -LiteralPath $stamp) -and (Get-Content -LiteralPath $stamp) -ceq $signature){continue}
                Set-Content -LiteralPath $stamp -Value 'Running'
                & ./Study.exe $seed $mode
                if($LASTEXITCODE){throw "Failed sea $seed mode $mode"}
                Set-Content -LiteralPath $stamp -Value $signature
            }
            Write-Host "Checked both worlds for $seed"
        }
    }
    & node "$PSScriptRoot/Analyse.cjs" $last ([int]$Check.IsPresent)
    if($LASTEXITCODE){throw 'Analysis failed'}
    if($Smoke){
        & node "$PSScriptRoot/History.cjs" ([int]$Check.IsPresent)
        if($LASTEXITCODE){throw 'Light diagram verification failed'}
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
