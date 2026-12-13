# Build a diagnostic copy only. The live bridge contains no test switches.
[CmdletBinding()]
param([string]$Root=(Join-Path $PSScriptRoot '../..'),[string]$Output,
      [ValidateRange(1,2)][int]$Workers=1,[switch]$Smoke,[switch]$ReportOnly,
      [switch]$Confirm,[switch]$Check)
$ErrorActionPreference='Stop'
$Root=(Resolve-Path -LiteralPath $Root).Path
if($Confirm -and $Smoke){throw 'The confirmation uses the complete set of controller seeds'}
if(!$Output){$Output=Join-Path $Root $(if($Confirm){'Saved/Recognition-confirm'}elseif($Smoke){'Saved/Recognition-smoke'}else{'Saved/Recognition'})}
$dir=(New-Item -ItemType Directory -Force -Path $Output).FullName
$count=if($Confirm){0}elseif($Smoke){1}else{24}
if(!$ReportOnly){
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install the MSVC C++ toolchain'}
    $ver=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc="$vs\VC\Tools\MSVC\$ver"
    $kits="$pf\Windows Kits\10"
    $sdk=Get-ChildItem "$kits\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} | Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install Windows SDK'}
    $oldInc=$env:INCLUDE
    $oldLib=$env:LIB
    Push-Location -LiteralPath $dir
    try{
        $env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
        $env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
        Write-Host "MSVC $ver, Windows SDK $sdk"
        foreach($source in 'Bridge','Bridge/Core','Source/ThirdParty/Lumen'){
            $dest=New-Item -ItemType Directory -Force -Path "src/$source"
            Get-ChildItem -LiteralPath "$Root/$source" -File | Where-Object {$_.Extension -in '.c','.inc','.h'} | Copy-Item -Destination $dest.FullName
        }
        New-Item -ItemType Directory -Force -Path 'src/Tests' | Out-Null
        Copy-Item -LiteralPath "$Root/Tests/Lab.h" -Destination 'src/Tests'
        Copy-Item -LiteralPath "$PSScriptRoot/Recognition.c" -Destination 'src'
        $brain='src/Bridge/Core/brain.h'
        $engine='src/Bridge/Core/engine.c'
        $prototypes=@'
static void inspect_input(Mote *a,const float *sensors);
static float inspect_drive(Mote *a,SocialBody *b,int k);
static void inspect_motor(Mote *a);
'@
        foreach($hook in @(
            @($brain,'#define LUMEN_BRAIN',("#define LUMEN_BRAIN"+[char]10+$prototypes)),
            @($brain,'Mote *teacher=sense(a,sensors);','Mote *teacher=sense(a,sensors); inspect_input(a,sensors);'),
            @($brain,'mu+=social->drive[k];','mu+=inspect_drive(a,social,k);'),
            @($engine,'if(s.materials.count)palm_decide(a,a->lessons!=seen?a->mentor:0);',
                'if(s.materials.count)palm_decide(a,a->lessons!=seen?a->mentor:0); inspect_motor(a);')
        )){
            $file,$key,$change=$hook
            $code=Get-Content -LiteralPath $file -Raw
            if([regex]::Matches($code,[regex]::Escape($key)).Count -ne 1){throw "Inspect anchor $key"}
            Set-Content -LiteralPath $file -Encoding utf8 -Value ($code.Replace($key,$change))
        }
        & "$vc\bin\Hostx64\x64\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FoRecognition.obj /FeRecognition.exe src/Recognition.c
        if($LASTEXITCODE){throw 'Compilation failed'}
        if($Confirm){& ./Recognition.exe confirm}else{& ./Recognition.exe train}
        if($LASTEXITCODE){throw 'Training test failed'}
        $seeds=@(if($count){71001..(71000+$count)})
        $done=@($seeds | ForEach-Object -Parallel {
            $ErrorActionPreference='Stop'
            Push-Location -LiteralPath $using:dir
            try{
                & ./Recognition.exe $_ | Write-Host
                if($LASTEXITCODE){throw "Failed seed $_"}
                $_
            }finally{Pop-Location}
        } -ThrottleLimit $Workers)
        if($done.Count -ne $count){throw 'Incomplete survey'}
    }finally{
        Pop-Location
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
    }
}
& node "$PSScriptRoot/Recognition.cjs" $dir $count $Root ([int]$Check.IsPresent)
if($LASTEXITCODE){throw 'Analysis failed'}
