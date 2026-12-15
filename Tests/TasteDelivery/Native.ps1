# Compile only the reader and a second copy of the same candidate. No
# instrumented source or render code is used by either history path.
$nativeInputs='LumenCore/LumenCore.c','LumenCore/Core','LumenCore/*.inc','Source/ThirdParty/Lumen/*.h'
function New-TasteReader([string]$Folder,[string]$Revision){
    $bin=(New-Item -ItemType Directory -Path "$Folder/Bin").FullName
    $source=(New-Item -ItemType Directory -Path "$bin/Core").FullName
    $folder = if (git -C $root ls-tree --name-only $Revision -- LumenCore) { "LumenCore" } else { "Bridge" }
    if ($LASTEXITCODE) { throw "Cannot identify core folder at $Revision" }
    $nativeInputs = "$folder/LumenCore.c", "$folder/Core", "$folder/*.inc", "Source/ThirdParty/Lumen/*.h"
    & git -C $root archive --format=tar "--output=$bin/Source.tar" $Revision -- @nativeInputs
    if($LASTEXITCODE){throw 'Cannot export native source'}
    & tar.exe -xf "$bin/Source.tar" -C $source
    if($LASTEXITCODE){throw 'Cannot extract native source'}
    if (Test-Path -LiteralPath "$source/LumenCore/LumenCore.c") {
        # The frozen adapters include Bridge/LumenCore.c. Keep the exported
        # source in place so public headers resolve their relative includes.
        New-Item -ItemType Directory -Path "$source/Bridge" | Out-Null
        Set-Content -LiteralPath "$source/Bridge/LumenCore.c" -Value '#include "../LumenCore/LumenCore.c"'
    }
    if(!(Test-Path -LiteralPath "$source/Source/ThirdParty/Lumen/LumeTaste.h")){
        throw 'Use a tested revision containing production rule 112'
    }
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install MSVC Desktop C++ tools'}
    $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc="$vs/VC/Tools/MSVC/$ver"
    $kits="$pf/Windows Kits/10"
    $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
        Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install a Windows SDK'}
    $inc=$env:INCLUDE
    $lib=$env:LIB
    Push-Location -LiteralPath $bin
    try {
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        $cc="$vc/bin/Hostx64/x64/cl.exe"
        $flags='/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8','/cgthreads1','/WX','/ICore'
        & $cc @flags /LD /DENTRY=candidate112 /FeCandidate112.dll "$PSScriptRoot/../BlueprintPerformance/Adapter.c"
        if($LASTEXITCODE){throw 'Candidate DLL compilation failed'}
        & $cc @flags /FeNativeReader112.exe "$PSScriptRoot/Reader.c" /link Candidate112.lib
        if($LASTEXITCODE){throw 'Reference reader compilation failed'}
        [ordered]@{head=$Revision;msvc=$ver;sdk=$sdk;flags=$flags} |
            ConvertTo-Json | Set-Content -LiteralPath Build.json -Encoding utf8
    } finally {
        $env:INCLUDE=$inc
        $env:LIB=$lib
        Pop-Location
    }
}

function Get-TasteReaderSeal([string]$Folder){
    $files=[ordered]@{}
    foreach($name in 'NativeReader112.exe','Candidate112.dll','Build.json'){
        $files[$name]=(Get-FileHash -LiteralPath "$Folder/Bin/$name").Hash
    }
    $tools=[ordered]@{}
    foreach($name in 'Reader.c','Reference.cjs','Native.ps1','../BlueprintPerformance/Adapter.c',
        '../BlueprintPerformance/Blueprint.csv','../Performance100/LiveTrace.h','../Performance100/NativeApi.h',
        '../FormsDelivery/Common.cjs'){
        $tools[$name]=(Get-FileHash -LiteralPath "$PSScriptRoot/$name").Hash
    }
    $build=Get-Content -Raw -LiteralPath "$Folder/Bin/Build.json" | ConvertFrom-Json
    if($build.head -cnotmatch '^[a-f0-9]{40}$'){throw 'Missing source revision'}
    [ordered]@{head=$build.head;files=$files;tools=$tools} | ConvertTo-Json -Depth 4
}
function Confirm-TasteReader([string]$Folder){
    $seal=Get-Content -Raw -LiteralPath "$Folder/Reader.json"
    if($seal.TrimEnd() -cne (Get-TasteReaderSeal $Folder)){throw 'Changed native reader or inputs'}
    $revision=($seal | ConvertFrom-Json).head
    & git -C $root diff --quiet $revision -- @nativeInputs
    if($LASTEXITCODE){throw 'Native inputs changed since preparation'}
}
function Invoke-TasteReference([string]$Folder,[switch]$Smoke){
    $reader="$Folder/Bin/NativeReader112.exe"
    Push-Location -LiteralPath $Folder
    try {
        $prefix=if($Smoke){'Smoke'}else{''}
        $mode=if($Smoke){'smoke'}else{'endpoints'}
        foreach($name in 'Openings','Endpoints'){
            if(Test-Path -LiteralPath "$prefix$name.csv"){throw 'Launch reference already attempted'}
        }
        & $reader $mode > "${prefix}Endpoints.csv"
        if($LASTEXITCODE){throw "Native reference failed in $Folder"}
        if($Smoke){
            & $reader trace > SmokeLive.csv
            if($LASTEXITCODE){throw 'Live reference smoke failed'}
        }
        & node "$PSScriptRoot/Reference.cjs" $mode $Folder
        if($LASTEXITCODE){throw 'Native reference checks failed'}
        if(!$Smoke){
            Get-TasteEndpointSeal $Folder | Set-Content -LiteralPath Endpoints.json -Encoding utf8
        }
    } finally {Pop-Location}
}
function Get-TasteEndpointSeal([string]$Folder){
    $entries=[ordered]@{}
    foreach($name in 'Reader.json','Openings.csv','Endpoints.csv'){
        $entries[$name]=(Get-FileHash -LiteralPath "$Folder/$name").Hash
    }
    $entries | ConvertTo-Json
}
function Confirm-TasteEndpoints([string]$Folder){
    Confirm-TasteReader $Folder
    if((Get-TasteEndpointSeal $Folder) -cne (Get-Content -LiteralPath "$Folder/Endpoints.json" -Raw).TrimEnd()){
        throw 'Native endpoints differ from their seal'
    }
}
