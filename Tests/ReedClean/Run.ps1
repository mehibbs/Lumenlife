[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$source="$root/Source/Lumenlife"
$out=(New-Item -ItemType Directory -Path "$root/Saved/ReedClean/$([guid]::NewGuid().ToString('N'))").FullName
Write-Output "Reed input fixture $out"
# Extend the portable canvas key set and exercise the engine's actual H binding.
$canvas=Get-Content -Raw "$root/Tests/ShoreView/Canvas.h"
$canvas.Replace('PageUp,PageDown','PageUp,PageDown,H,End').Replace('../../Source/Lumenlife/','') |
    Set-Content "$out/Canvas.h"
$session=Get-Content -Raw "$source/ReedSession.cpp"
$begin=$session.IndexOf('void ALumeStage::ReedInput(')
$end=$session.IndexOf('void ALumeStage::CloseReed(')
if($begin -lt 0 -or $end -le $begin){throw 'Review the reed dispatch fixture'}
$session.Substring($begin,$end-$begin) | Set-Content "$out/Input.inl"
$pf=[Environment]::GetFolderPath('ProgramFilesX86')
$vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$version=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc="$vs/VC/Tools/MSVC/$version"
$kits="$pf/Windows Kits/10"
$sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
    Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $out
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $flags='/nologo','/std:c++17','/cgthreads1','/EHsc','/utf-8','/W4','/WX','/DWITH_ENGINE=1'
    & "$vc/bin/Hostx64/x64/cl.exe" @flags /I. "/I$source" "/I$root/Source/ThirdParty/Lumen" /FeClean.exe "$PSScriptRoot/Clean.cpp"
    if($LASTEXITCODE){throw 'Input compilation failed'}
    & ./Clean.exe | Tee-Object Result.txt
    if($LASTEXITCODE){throw 'Reed input regression'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
