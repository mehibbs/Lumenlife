# Native diagnostics only. One serial worker, development seeds only.
[CmdletBinding()]
param([ValidateSet('All','Task','Field')][string]$Study='All',
      [switch]$Smoke,[switch]$Check,[switch]$ReportOnly)
$ErrorActionPreference='Stop'
$Study=switch($Study){'Field'{'Field'} 'Task'{'Task'} 'All'{'All'}}
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$tag=if($Smoke){'Adaptation-smoke'}else{'Adaptation'}
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/$tag").FullName
$count=if($Smoke){1}else{48}
function Add-Probe([string]$File,[string]$Anchor,[string]$Replacement){
    $code=Get-Content -LiteralPath $File -Raw
    if([regex]::Matches($code,[regex]::Escape($Anchor)).Count -ne 1){throw "Review $File at $Anchor"}
    Set-Content -LiteralPath $File -Value ($code.Replace($Anchor,$Replacement)) -Encoding utf8 -NoNewline
}
if(!$ReportOnly){
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install MSVC C++ tools'}
    $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc="$vs\VC\Tools\MSVC\$ver"
    $kits="$pf\Windows Kits\10"
    $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
        Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install the Windows SDK'}
    $oldInc=$env:INCLUDE
    $oldLib=$env:LIB
    Push-Location -LiteralPath $dir
    try{
        $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
        $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
        Write-Host "MSVC $ver, Windows SDK $sdk"
        foreach($source in 'Bridge','Bridge/Core','Source/ThirdParty/Lumen'){
            $dest=New-Item -ItemType Directory -Force -Path "src/$source"
            Get-ChildItem -LiteralPath "$root/$source" -File | Where-Object {$_.Extension -in '.c','.inc','.h'} |
                Copy-Item -Destination $dest.FullName
        }
        New-Item -ItemType Directory -Force -Path 'src/Tests' | Out-Null
        Copy-Item -LiteralPath "$root/Tests/Lab.h" -Destination 'src/Tests'
        Get-ChildItem -LiteralPath $PSScriptRoot -File | Where-Object {$_.Extension -in '.c','.h'} | Copy-Item -Destination 'src'
        $cc="$vc/bin/Hostx64/x64/cl.exe"
        $flags=@('/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8')
        if($Study -ne 'Field'){
            # Reuse the exact fixed cues and choice routine of Recognition.
            $parts=(Get-Content "$root/Tests/Social/Recognition.c" -Raw) -csplit 'static void session\('
            if($parts.Count -ne 2){throw 'Review the Recognition task helpers'}
            Set-Content -LiteralPath 'src/Fixed.h' -Value $parts[0] -Encoding utf8
            $abi='src/Source/ThirdParty/Lumen/LumeSocial.h'
            Add-Probe $abi 'LL_SOCIAL_INPUTS=4' 'LL_SOCIAL_INPUTS=7'
            & $cc @flags /FoTask.obj /FeTask.exe src/Task.c
            if($LASTEXITCODE){throw 'Task compilation failed'}
            & ./Task.exe
            if($LASTEXITCODE){throw 'Controller test failed'}
            Copy-Item -LiteralPath "$root/Source/ThirdParty/Lumen/LumeSocial.h" -Destination $abi
        }
        if($Study -ne 'Task'){
            # Keep the unmodified four-input learner. Exchange two records'
            # outcomes immediately before the ordinary read, on a fork only.
            $social='src/Bridge/Core/social.h'
            $engine='src/Bridge/Core/engine.c'
            $prototypes=@'
#define LUMEN_SOCIAL_H
static void inspect(Mote *a,LLSocialMemory *m);
static void motor(Mote *a);
static void receipt(Mote *a,Mote *b,float amount,int gift);
static void meal(Mote *a,Mote *b,float credit);
'@
            Add-Probe $social '#define LUMEN_SOCIAL_H' $prototypes
            Add-Probe $social 'memcpy(b->input,m->trace' 'inspect(a,m); memcpy(b->input,m->trace'
            Add-Probe $social 'a->lastContact=b->lastContact=s.tick;' 'receipt(actor,peer,amount,gift); a->lastContact=b->lastContact=s.tick;'
            Add-Probe $social 'm->lastContact=s.tick;m->shared++;' 'meal(a,other,credit); m->lastContact=s.tick;m->shared++;'
            $anchor='if(s.materials.count)palm_decide(a,a->lessons!=seen?a->mentor:0);'
            Add-Probe $engine $anchor "$anchor motor(a);"
            & $cc @flags /FoField.obj /FeField.exe src/Field.c
            if($LASTEXITCODE){throw 'Field compilation failed'}
            foreach($seed in 71001..(71000+$count)){
                & ./Field.exe $seed
                if($LASTEXITCODE){throw "Field test failed in $seed"}
            }
        }
    }finally{
        Pop-Location
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
    }
}
& node "$PSScriptRoot/Report.cjs" $dir $Study $count ([int]$Check.IsPresent)
if($LASTEXITCODE){throw 'Adaptation report failed'}
