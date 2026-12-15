# Single-process samples on two historical seas. Only Replay advances a world.
[CmdletBinding()]
param([ValidateSet('Fixtures','Replay','Analyse','Check')][string]$Phase='Fixtures',
      [ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag='Footprint',[switch]$Verify)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
if($Phase -eq 'Check'){
    & node "$PSScriptRoot/Check.cjs"
    if($LASTEXITCODE){throw 'Footprint archive failed'}
    return
}
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Shore106A/$Tag").FullName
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
Push-Location -LiteralPath $dir
try {
    $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    $cc="$vc/bin/Hostx64/x64/cl.exe"
    $flags='/nologo','/TC','/std:c11','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
    & $cc @flags "/I$root" /FoGeometry.obj /FeGeometry.exe "$PSScriptRoot/Geometry.c"
    if($LASTEXITCODE){throw 'Geometry compilation failed'}
    & ./Geometry.exe fixtures
    if($LASTEXITCODE){throw 'Geometry fixture failed'}
    if($Phase -ne 'Analyse'){
        foreach($folder in 'LumenCore','LumenCore/Core','Source/ThirdParty/Lumen'){
            $dest=New-Item -ItemType Directory -Path "src/$folder" -Force
            Get-ChildItem -LiteralPath "$root/$folder" -File | Where-Object Extension -in '.h','.inc','.c' |
                Copy-Item -Destination $dest.FullName
        }
        $decl=@'
static void before_return(const LLFrond *,int);
static void after_return(const LLFrond *,int);
static void after_upkeep(void);
static void access_at(Mote *);
static void on_grab(Mote *,int);
static void shade_at(Mote *,float,float,int);
'@
        $materials='src/LumenCore/Core/materials.h'
        foreach($hook in @(
            @($materials,'/* TEST:material-declarations */',$decl),
            @($materials,'/* TEST:before-regrowth */','before_return(p,index);'),
            @($materials,'/* TEST:after-regrowth */','after_return(p,index);'),
            @($materials,'/* TEST:grip-enabled */','access_at(a);'),
            @($materials,'/* TEST:before-grab */','on_grab(a,piece);'),
            @($materials,'/* TEST:shade-resolved */','shade_at(a,cost,high,best);'),
            @('src/LumenCore/Core/engine.c','/* TEST:after-upkeep */','after_upkeep();')
        )){
            $file,$key,$replacement=$hook
            $content=Get-Content -LiteralPath $file -Raw
            if([regex]::Matches($content,[regex]::Escape($key)).Count -ne 1){throw "Check observer anchor $key"}
            Set-Content -LiteralPath $file -Encoding utf8 -NoNewline -Value ($content.Replace($key,$replacement))
        }
        & $cc @flags "/I$dir/src" /FoCapture.obj /FeCapture.exe "$PSScriptRoot/Capture.c"
        if($LASTEXITCODE){throw 'Observer compilation failed'}
    }
    if($Phase -eq 'Fixtures'){return}
    if($Phase -eq 'Replay'){
        & ./Capture.exe
        if($LASTEXITCODE){throw 'Archived history mismatch'}
        & ./Geometry.exe verify
        if($LASTEXITCODE){throw 'Clean comparison failed'}
    }
    & ./Geometry.exe analyse
    if($LASTEXITCODE){throw 'Footprint analysis failed'}
    if($Verify){
        & node "$PSScriptRoot/Check.cjs" $dir
        if($LASTEXITCODE){throw 'Footprint verification failed'}
    }
    Write-Output "Tables in $dir"
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
