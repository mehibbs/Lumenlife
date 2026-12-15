# Import only the pinned-export helper. No historical suites are run.
. "$PSScriptRoot/../Performance107/Prepare.ps1"
$prior='fd348106f1b93b7316aa60c3228fb56a014cbb56'
$candidate='4421df7ddc94018860e739acc1858b9cae1a80c1'
$candidateFolder = 'Bridge'
if ($CompareCommit) {
    $prior = '9d9700c0d2064f18b799a2eddd098f0e7513a37a'
    $candidate = $CompareCommit
    if (git -C $root ls-tree --name-only $candidate -- LumenCore) {
        $candidateFolder = 'LumenCore'
    }
}

function Confirm-ReturnSources {
    if ($CompareCommit) {
        if ((git -C $root rev-parse 'v12.9^{}') -cne $prior) { throw 'Unexpected 12.9 release' }
        git -C $root merge-base --is-ancestor $prior $candidate
        if ($LASTEXITCODE) { throw 'Expected a commit descended from 12.9' }
        git -C $root diff --quiet $prior -- Tests/BlueprintPerformance/Adapter.c Tests/Performance100/NativeApi.h Tests/ReturnNative/Bench.c Tests/ReturnNative/Clock.cpp Tests/ReturnNative/Clock.h Tests/ReturnNative/Expected.csv Tests/ReturnNative/Check.cjs
        if ($LASTEXITCODE) { throw 'Review changed 12.9 workload or adapters' }
        return
    }
    if((git -C $root rev-parse 'v11.2^{}') -cne $prior -or
       (git -C $root rev-parse 'v12.8^{}') -cne $candidate){throw 'Unexpected release tags'}
    git -C $root diff --quiet $prior $candidate -- Bridge Source/ThirdParty Tests/ShoreReplay/Standalone.h
    if($LASTEXITCODE){throw 'Recheck native equivalence and clock adapter'}
    git -C $root diff --quiet $candidate -- Tests/BlueprintPerformance/Adapter.c Tests/Performance100/NativeApi.h
    if($LASTEXITCODE){throw 'Changed native ABI adapter'}
}

function New-ReturnNative([string]$Bin) {
    Confirm-ReturnSources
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
    Push-Location -LiteralPath $Bin
    try {
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        $compiler="$vc/bin/Hostx64/x64/cl.exe"
        $flags='/nologo','/O2','/fp:strict','/MD','/utf-8','/cgthreads1','/WX'
        $c='/TC','/std:c11'
        $cpp='/std:c++17','/EHsc','/W4','/Iinclude'
        foreach($name in 'CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager'){
            New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
        }
        $extra='Source/Lumenlife','Tests/ShoreReplay/Standalone.h'
        Export-ReviewSource r112 $prior $extra
        # Keep historical arm labels and includes in the unchanged 12.9 benchmark.
        if ($candidateFolder -eq 'Bridge') {
            Export-ReviewSource r128 $candidate $extra
        } else {
            New-Item -ItemType Directory -Path r128 | Out-Null
            git -C $root archive --format=tar "--output=$Bin/r128.tar" $candidate -- LumenCore Source/ThirdParty/Lumen @extra
            if ($LASTEXITCODE) { throw 'Cannot export refactored sources' }
            tar.exe -xf r128.tar -C r128
            if ($LASTEXITCODE) { throw 'Cannot extract refactored sources' }
            if (Test-Path -LiteralPath "r128/LumenCore/LumenCore.c") {
                # The frozen adapters include Bridge/LumenCore.c. Keep the exported
                # source in place so public headers resolve their relative includes.
                New-Item -ItemType Directory -Path "r128/Bridge" | Out-Null
                Set-Content -LiteralPath "r128/Bridge/LumenCore.c" -Value '#include "../LumenCore/LumenCore.c"'
            }
        }
        foreach($v in 112,128){
            & $compiler @flags @c /c "/Ir$v" "/DENTRY=core$v" "/FoCore$v.obj" "$PSScriptRoot/../BlueprintPerformance/Adapter.c"
            if($LASTEXITCODE){throw "Core $v compilation failed"}
            $paths="/Ir$v/Source/ThirdParty/Lumen","/Ir$v/Source/Lumenlife","/Ir$v/Tests/ShoreReplay"
            & $compiler @flags @cpp @paths /LD "/DCLOCK_ENTRY=clock$v" "/FoClock$v.obj" "/FeNative$v.dll" "$PSScriptRoot/Clock.cpp" "Core$v.obj" Crypt32.lib
            if($LASTEXITCODE){throw "Clock $v compilation failed"}
        }
        & $compiler @flags @c /Ir128 /FeReturnNative.exe "$PSScriptRoot/Bench.c" /link Native112.lib Native128.lib
        if($LASTEXITCODE){throw 'Independent native reference failed to build'}
        [ordered]@{
            prior=$prior
            candidate=$candidate
            bridge=(git -C $root rev-parse "${candidate}:$candidateFolder")
            thirdParty=(git -C $root rev-parse "${candidate}:Source/ThirdParty")
            msvc=$ver
            sdk=$sdk
            flags=$flags
            c=$c
            cpp=$cpp
        } | ConvertTo-Json | Set-Content Build.json
    } finally {
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
        Pop-Location
    }
}
