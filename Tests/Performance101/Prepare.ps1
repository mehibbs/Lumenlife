# Build a small native reader against clean exports. The released DLL and
# the candidate keep separate simulation globals. No changes to either core.
$release100='41636a6a8af2a4efa2e5f9d9028e9a0fa25b7d82'
$package100='71cf2560041e2c87dfdf01119891e63e9bda836c893f14e1e35284355651fdd1'
. "$PSScriptRoot/../NativeExport.ps1"
function New-BodyReader([string]$Root,[string]$Out,[string]$Revision){
    $extra = 'Tests/Performance100/FramesNative.c', 'Tests/Performance100/NativeCore.c', 'Tests/Performance100/NativeApi.h'
    $null = Export-NativeSource $Root $release100 "$Out/Reference" -Extra $extra
    $null = Export-NativeSource $Root $Revision "$Out/Candidate" -Extra $extra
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
    Push-Location -LiteralPath $Out
    try {
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        $flags='/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8'
        $cc="$vc/bin/Hostx64/x64/cl.exe"
        & $cc @flags /LD /IReference /FoNative100.obj /FeNative100.dll Reference/Tests/Performance100/NativeCore.c
        if($LASTEXITCODE){throw 'Reference DLL failed to build'}
        # The sealed 10.1 caller expects main(void). Newer frame readers can
        # also emit Load rows, which the caller already appends itself. Select
        # the no-option command line without editing either source.
        $includes = @('/ICandidate')
        $frames = 'Candidate/Tests/Performance100/FramesNative.c'
        if (Select-String -Quiet -CaseSensitive -LiteralPath $frames -Pattern '^\s*int\s+main\s*\(\s*int\s+\w+\s*,') {
            $wrapper = New-Item -ItemType Directory -Path 'Compat/Tests/Performance100'
            Set-Content -LiteralPath "$wrapper/FramesNative.c" -Encoding ascii -Value @'
#undef main
#define main frame_endpoints_cli
#include "../../../Candidate/Tests/Performance100/FramesNative.c"
#undef main
static int frame_endpoints_100(void) {
    char *arguments[] = {"FramesNative", NULL};
    return frame_endpoints_cli(1, arguments);
}
'@
            $includes = @('/ICompat') + $includes
        }
        & $cc @flags @includes /FoNative101.obj /FeNative101.exe "$PSScriptRoot/Native.c" /link Native100.lib
        if($LASTEXITCODE){throw 'Candidate reader failed to build'}
        [ordered]@{reference=$release100;candidate=$Revision;msvc=$ver;sdk=$sdk} |
            ConvertTo-Json | Set-Content -LiteralPath Build.json
    } finally {
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
        Pop-Location
    }
}
