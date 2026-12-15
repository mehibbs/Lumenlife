# Export exactly the two native source revisions. The wrappers remain outside
# both trees and no time probes are inserted in the core.
$root=(Resolve-Path "$PSScriptRoot/../..").Path
$prior='36b2598e14a5622590cedf85b1d711e6f53f90de'
$inputs='LumenCore/LumenCore.c','LumenCore/Core','LumenCore/*.inc','Source/ThirdParty/Lumen/*.h'
function Export-BlueprintCore([string]$Name,[string]$Revision){
    $dest=(New-Item -ItemType Directory -Path $Name).FullName
    $folder = if (git -C $root ls-tree --name-only $Revision -- LumenCore) { "LumenCore" } else { "Bridge" }
    if ($LASTEXITCODE) { throw "Cannot identify core folder at $Revision" }
    $inputs = "$folder/LumenCore.c", "$folder/Core", "$folder/*.inc", "Source/ThirdParty/Lumen/*.h"
    & git -C $root archive --format=tar "--output=$dest.tar" $Revision -- @inputs
    if($LASTEXITCODE){throw "Cannot export $Revision"}
    & tar.exe -xf "$dest.tar" -C $dest
    if($LASTEXITCODE){throw "Cannot extract $Revision"}
    if (Test-Path -LiteralPath "$dest/LumenCore/LumenCore.c") {
        # The frozen adapters include Bridge/LumenCore.c. Keep the exported
        # source in place so public headers resolve their relative includes.
        New-Item -ItemType Directory -Path "$dest/Bridge" | Out-Null
        Set-Content -LiteralPath "$dest/Bridge/LumenCore.c" -Value '#include "../LumenCore/LumenCore.c"'
    }
}
function New-BlueprintBinaries([string]$Bin){
    $candidate=git -C $root rev-parse HEAD
    if($LASTEXITCODE){throw 'Cannot read candidate revision'}
    & git -C $root diff --quiet HEAD -- @inputs
    if($LASTEXITCODE){throw 'Native changes differ from the candidate revision'}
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
        $flags='/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8','/cgthreads1','/WX'
        Export-BlueprintCore r106 $prior
        Export-BlueprintCore r110 $candidate
        & $compiler @flags /Ir106 /LD /DENTRY=prior106 /FoPrior106.obj /FePrior106.dll "$PSScriptRoot/Adapter.c"
        if($LASTEXITCODE){throw 'Prior build failed'}
        & $compiler @flags /Ir110 /LD /DENTRY=candidate110 /FoCandidate110.obj /FeCandidate110.dll "$PSScriptRoot/Adapter.c"
        if($LASTEXITCODE){throw 'Candidate build failed'}
        foreach($name in 'Reader','Bench'){
            & $compiler @flags /Ir110 "/Fo${name}110.obj" "/Fe${name}110.exe" "$PSScriptRoot/$name.c" /link Prior106.lib Candidate110.lib
            if($LASTEXITCODE){throw "$name build failed"}
        }
        [ordered]@{prior=$prior;candidate=$candidate;msvc=$ver;sdk=$sdk;flags=$flags} |
            ConvertTo-Json | Set-Content -LiteralPath Build.json
    } finally {
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
        Pop-Location
    }
}
