[CmdletBinding()]
param([ValidatePattern('^[a-zA-Z0-9_-]+$')][string]$Tag='Native')
. "$PSScriptRoot/Session.ps1"
$out=(New-Item -ItemType Directory "$root/Saved/Performance97/$Tag").FullName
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
    foreach($sub in 'Bridge','Bridge/Core','Source/ThirdParty/Lumen'){
        $dest=New-Item -ItemType Directory -Path "$out/$sub"
        Get-ChildItem -LiteralPath "$root/$sub" -File | Where-Object {$_.Extension -in '.c','.inc','.h'} | Copy-Item -Destination $dest.FullName
    }
    foreach($app in 'Plain97','Profile97'){
        $flags=@()
        if($app -eq 'Profile97'){
            $flags+='/DPHASES'
            $brain="$out/Bridge/Core/brain.h"
            $engine="$out/Bridge/Core/engine.c"
            $hooks=@{
                BEFORE_SENSE = '() long long mark=stamp()'
                AFTER_SENSE = '(actor,inputs) sensing+=stamp()-mark; choices++'
                BEFORE_RESPONSE = '(actor,inputs,demo) mark=stamp()'
                AFTER_RESPONSE = '(actor) learning+=stamp()-mark'
            }
            foreach($name in $hooks.Keys){
                $site="#ifdef LL_TEST_$name"
                Edit-Once $brain $site ("#define LL_TEST_$name"+$hooks[$name]+[char]10+$site)
            }
            Edit-Once $engine 'senseGrid();' 'long long stage=stamp(); senseGrid(); gridTime+=stamp()-stage;'
            Edit-Once $engine 'int offset=s.n?pick(s.n):0;' 'stage=stamp(); int offset=s.n?pick(s.n):0;'
            Edit-Once $engine 'if(s.materials.count)materials_end();' 'contacts+=stamp()-stage; if(s.materials.count)materials_end();'
        }
        & "$vc/bin/Hostx64/x64/cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 @flags "/I$out" "/Fo$out/$app.obj" "/Fe$out/$app.exe" "$PSScriptRoot/Native.c"
        if($LASTEXITCODE){throw "Build failed for $app"}
    }
} finally {
    $env:INCLUDE=$oldInc
    $env:LIB=$oldLib
}
foreach($app in 'Plain97','Profile97'){
    foreach($attempt in 1..3){
        $dir="$out/$app-$attempt"
        # Redirect native output into the trial folder with the same sampling as the game.
        $load=Invoke-Trial "$out/$app.exe" $dir @() -Native
        $data=Import-Csv "$dir/Output.csv"
        if($data.Count -ne 32){throw "Incomplete $app"}
        $summary=[pscustomobject]@{app=$app;attempt=$attempt;polls=$load.polls;overlap=$load.overlap;peakWS=$load.peakWS;maxPrivate=$load.maxPrivate}
        $summary | Export-Csv "$out/NativeJobs.csv" -UseQuotes Never -Append
        if(!$load.overlap){break}
    }
    if($load.overlap){throw 'Competing job'}
    Copy-Item "$dir/Output.csv" "$out/$app.csv"
    "PASS $app $($data.Count) rows, $($load.polls) polls, $($load.overlap) overlaps"
}
