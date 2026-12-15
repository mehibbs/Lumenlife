# No project files or historical tests are edited. The three limited
# histories and their one-step controls run serially in local scratch.
[CmdletBinding()]
param([ValidateSet('Fixtures','Cases','Check','Report','Build','Compare')][string]$Phase='Fixtures',
    [switch]$Verify,[string]$PeerSource,[string]$PeerData)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$dir=(New-Item -ItemType Directory -Force -Path "$root/Saved/Service105F").FullName
if($Phase -eq 'Compare'){
    if(!$PeerSource){$PeerSource="$root/Tests/Renewal/Placement.c"}
    if(!$PeerData){$PeerData="$root/Notes/Data/10.5/Renewal"}
    $PeerSource=(Resolve-Path -LiteralPath $PeerSource).Path
    $PeerData=(Resolve-Path -LiteralPath $PeerData).Path
}
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
Push-Location -LiteralPath $dir
try {
    if($Phase -in 'Cases','Build','Fixtures','Compare'){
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
        if($Phase -eq 'Compare'){
            & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /cgthreads1 /fp:strict /MD /utf-8 /WX "/I$PSScriptRoot" /FoRepeat.obj /FeRepeat.exe $PeerSource
            if($LASTEXITCODE){throw 'Independent placement replay compilation failed'}
            & ./Repeat.exe
            if($LASTEXITCODE){throw 'Independent placement replay failed'}
            & node "$PSScriptRoot/Compare.cjs" $PeerData
            if($LASTEXITCODE){throw 'Placement comparison failed'}
            return
        }
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /cgthreads1 /fp:strict /MD /utf-8 /WX /FoRotation.obj /FeRotation.exe "$PSScriptRoot/Rotation.c"
        if($LASTEXITCODE){throw 'Rotation fixture compilation failed'}
        & ./Rotation.exe
        if($LASTEXITCODE){throw 'Rotation controls failed'}
        if($Phase -eq 'Fixtures'){
            & node "$PSScriptRoot/Study.cjs" fixtures
            if($LASTEXITCODE){throw 'Service fixtures failed'}
            return
        }
        foreach($source in 'LumenCore','LumenCore/Core','Source/ThirdParty/Lumen'){
            $dest=New-Item -ItemType Directory -Force -Path "src/$source"
            Get-ChildItem -LiteralPath "$root/$source" -File | Where-Object {$_.Extension -in '.c','.inc','.h'} | Copy-Item -Destination $dest.FullName
        }
        $file='src/LumenCore/Core/materials.h'
        $src=(Get-Content -LiteralPath $file -Raw).Replace([string][char]13,'')
        $decl=Get-Content -Raw -LiteralPath "$PSScriptRoot/Taps.h"
        foreach($hook in @(
            @('/* TEST:material-declarations */',$decl),
            @('/* TEST:before-visit-credit */','capture_increment(a,i,saving,v);'),
            @('/* TEST:material-effort */','capture_effort(a,effort);'),
            @('/* TEST:shade-candidate */','p=cover_at(a,i); if(!p)continue;'),
            @('/* TEST:shade-winner */','p=cover_at(a,best);'),
            @('/* TEST:shade-resolved */','capture_shade(a,cost,effort,best,high,other);'),
            @('/* TEST:before-unlink */','capture_edge(a,b,0,0,0,0);'),
            @('/* TEST:link-added */','float oldP=p->wear,oldQ=q->wear;'),
            @('/* TEST:after-repair-wear */','capture_edge(index,j,a,2,oldP,oldQ);'),
            @('/* TEST:join-without-repair */','else capture_edge(index,j,a,1,oldP,oldQ);'),
            @('/* TEST:before-release */','capture_release(a,i);')
        )){
            $key,$replacement=$hook
            if([regex]::Matches($src,[regex]::Escape($key)).Count -ne 1){throw "Check observer anchor $key"}
            $src=$src.Replace($key,$replacement)
        }
        Set-Content -LiteralPath $file -Encoding utf8 -NoNewline -Value $src
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /cgthreads1 /fp:strict /MD /utf-8 /WX /Isrc/LumenCore /FoService.obj /FeService.exe "$PSScriptRoot/Service.c"
        if($LASTEXITCODE){throw 'Service reader compilation failed'}
        if($Phase -eq 'Build'){return}
        & ./Service.exe
        if($LASTEXITCODE){throw 'Service record failed'}
    }
    $mode=if($Phase -eq 'Check'){'check'}elseif($Phase -eq 'Fixtures'){'fixtures'}elseif($Verify){'verify'}else{'report'}
    & node "$PSScriptRoot/Study.cjs" $mode
    if($LASTEXITCODE){throw 'Service checks failed'}
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
    Pop-Location
}
