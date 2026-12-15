[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore102C").FullName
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
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    # Observe the real debit before release, changes to links, or slot reuse.
    # The checkout's native files stay untouched.
    New-Item -ItemType Directory -Force -Path "$out/Core" | Out-Null
    Copy-Item -LiteralPath "$root/LumenCore/LumenCore.c" -Destination $out
    Copy-Item -LiteralPath "$root/LumenCore/Core/engine.c" -Destination "$out/Core"
    $source=Get-Content -Raw -LiteralPath "$root/LumenCore/Core/materials.h"
    foreach($hook in @(
        @('static float materials_cost(', 'static void observe_charge(const Mote *a,float effort);'),
        @('if(m->controls&MAT_NO_COVER)return cost+effort;', 'observe_charge(a,effort);')
    )){
        $match,$insert=$hook
        if([regex]::Matches($source,[regex]::Escape($match)).Count -ne 1){throw "Inspect hook $match"}
        $source=$source.Replace($match,$insert+[char]10+'    '+$match)
    }
    Set-Content -Encoding utf8 -LiteralPath "$out/Core/materials.h" -Value $source
    & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 "/I$out" "/I$root/LumenCore" "/I$root/LumenCore/Core" "/Fo$out/Controls.obj" "/Fe$out/Controls.exe" "$PSScriptRoot/Controls.c"
    if($LASTEXITCODE){throw 'Attempt controls compilation failed'}
    & "$out/Controls.exe"
    if($LASTEXITCODE){throw 'Attempt controls failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
