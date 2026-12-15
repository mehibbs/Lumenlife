# View checks the embedded recording and writes all 28 cards without a sea.
# Capture runs the four historical Wild seas once, stopping at tick 9600.
# Review -Tape <capture directory name> checks the hashes, replays neural
# inputs only and requires an exact match to the embedded recording.
[CmdletBinding()]
param(
    [ValidateSet('Capture','Review','View')][string]$Phase = 'View',
    [ValidatePattern('^[a-f0-9]{32}$')][string]$Tape
)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$base = "$root/Saved/HabitView"
if (($Phase -eq 'Review') -ne [bool]$Tape) { throw 'Specify -Tape only with -Phase Review' }
$out = New-Item -ItemType Directory -Path "$base/$([guid]::NewGuid().ToString('N'))" -Force
$kit = [Environment]::GetFolderPath('ProgramFilesX86')
$vs = & "$kit/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install MSVC Desktop C++ tools' }
$version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
$vc = "$vs/VC/Tools/MSVC/$version"
$kits = "$kit/Windows Kits/10"
$sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/ucrt/stdio.h" } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
if (!$sdk) { throw 'Install a Windows SDK' }
$compiler = "$vc/bin/Hostx64/x64/cl.exe"
$flags = '/nologo','/O2','/cgthreads1','/fp:strict','/MD','/utf-8','/WX'
$native = '/TC','/std:c11',"/I$out","/I$root/Bridge","/I$root/Bridge/Core"

function Write-HabitSource([string]$File, [System.Collections.IDictionary]$Hooks) {
    $text = (Get-Content -LiteralPath "$root/Bridge/$File" -Raw).Replace("`r",'')
    foreach ($key in $Hooks.Keys) {
        if ([regex]::Matches($text,[regex]::Escape($key)).Count -ne 1) {
            throw "Review the hook in $File at $key"
        }
        $text = $text.Replace($key,$Hooks[$key].Replace("`r",''))
    }
    Set-Content -LiteralPath "Bridge/$File" -Value $text -Encoding utf8 -NoNewline
}

$originalInclude = $env:INCLUDE
$originalLib = $env:LIB
$process = Get-Process -Id $PID
$mask = $process.ProcessorAffinity.ToInt64()
Push-Location -LiteralPath $out.FullName
try {
    $process.ProcessorAffinity = [IntPtr]($mask -band (-$mask))
    $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
    $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
    Write-Output "MSVC $version SDK $sdk scratch $out"
    if ($Phase -ne 'View') {
        New-Item -ItemType Directory -Path Bridge/Core | Out-Null
        Copy-Item "$root/Bridge/LumenCore.c" Bridge
    }
    if ($Phase -eq 'Capture') {
        Write-HabitSource 'Core/engine.c' ([ordered]@{
            '#include "wild.h"' = 'static void admit_life(Mote *a);
static void lost_life(int id);
static void allocate_light(int index);
static void sensed(Mote *a, int index, int remains, float vision, float closest, Mote *teacher);
static void exploration(float draw);
static void heading_applied(Mote *a, int walking);
#include "wild.h"'
            's.lights[i]=(Light){x,y,type,s.tick};' = 's.lights[i]=(Light){x,y,type,s.tick};
    allocate_light(i);'
            'a->ageLimit=HZ*(138+68*rnd()+a->gene[2]*32);' = 'a->ageLimit=HZ*(138+68*rnd()+a->gene[2]*32);
  admit_life(a);'
            'tide_death(a);' = 'lost_life(a->id);
      tide_death(a);'
            'float foot=a->gene[5],swift=' = 'heading_applied(a,on);
  float foot=a->gene[5],swift='
        })
        Write-HabitSource 'Core/brain.h' ([ordered]@{
            '#ifdef LL_TEST_FOOD_CUE' = '#define LL_TEST_FOOD_CUE(actor,index,remains,cue,vision,distance,demo) sensed(actor,index,remains!=NULL,vision,distance,demo)
#ifdef LL_TEST_FOOD_CUE'
            '#ifdef LL_TEST_EXPLORATION' = '#define LL_TEST_EXPLORATION(axis,draw) if(!(axis)) exploration(draw)
#ifdef LL_TEST_EXPLORATION'
        })
        & $compiler @flags @native /FeCapture.exe "$PSScriptRoot/Capture.c"
        if ($LASTEXITCODE) { throw 'Capture compilation failed' }
        $expected = Import-Csv "$root/Notes/Data/10.0/Field/Field.csv" |
            Where-Object { $_.seed -in 71001..71004 -and $_.rules -eq 3 -and $_.tick -in 1920,9600 } |
            ForEach-Object { $_.seed,$_.rules,$_.tick,$_.hash,$_.tideHash,$_.rng,$_.decisions -join ',' }
        if ($expected.Count -ne 8) { throw 'Historical Wild checkpoints missing' }
        $expected | ./Capture.exe | Tee-Object -FilePath Stops.csv
        if ($LASTEXITCODE) { throw 'Historical replay mismatch' }
        Get-FileHash *.bin | Select-Object Hash,@{n='Name';e={Split-Path $_.Path -Leaf}} | Export-Csv Tape.csv
        Write-Output "PASS eight historical checkpoints. Use -Phase Review -Tape $($out.Name)"
        return
    }
    if ($Phase -eq 'Review') {
        $receipts = Import-Csv "$base/$Tape/Tape.csv"
        foreach ($seed in 71001..71004) {
            $file = "$seed.bin"
            $digest = (Get-FileHash -LiteralPath "$base/$Tape/$file").Hash
            if ($digest -ne ($receipts | Where-Object Name -eq $file).Hash) { throw "Bad tape $file" }
        }
        # The hand receives the observed measurements. No native world advances here.
        Write-HabitSource 'Core/engine.c' ([ordered]@{
            '#include "palm.h"' = 'static float recordedLocal[8];
#include "palm.h"'
        })
        Write-HabitSource 'Core/palm.h' ([ordered]@{
            'materials_sense(a,z);' = 'memcpy(z,recordedLocal,sizeof recordedLocal);'
        })
        & $compiler @flags @native /FeReview.exe "$PSScriptRoot/Review.c"
        if ($LASTEXITCODE) { throw 'Review compilation failed' }
        & ./Review.exe "$base/$Tape" | Tee-Object -FilePath Review.log
        if ($LASTEXITCODE) { throw 'Review failed' }
        $observed = (Get-Content -LiteralPath HabitRecord.inl -Raw).Replace("`r",'')
        $archive = (Get-Content -LiteralPath "$root/Source/Lumenlife/HabitRecord.inl" -Raw).Replace("`r",'')
        if ($observed -cne $archive) { throw 'The recording differs from the reconstructed history' }
        Write-Output 'PASS recording, key, commands and delayed controls'
    }
    New-Item -ItemType File -Path CoreMinimal.h | Out-Null
    New-Item -ItemType File -Path InputCoreTypes.h | Out-Null
    # Use the actual input branches in their merged order. Other foreground
    # panels are closed for this test, as required to see the Worlds menu.
    $source = "$root/Source/Lumenlife"
    $stage = Get-Content -Raw -LiteralPath "$source/Landfall.cpp"
    $wild = Get-Content -Raw -LiteralPath "$source/WildSeas.cpp"
    function Get-HabitFragment([string]$Text, [string]$First, [string]$After) {
        $start = $Text.IndexOf($First, [StringComparison]::Ordinal)
        if ($start -lt 0) { throw "Missing Habit adapter start $First" }
        $end = $Text.IndexOf($After, $start, [StringComparison]::Ordinal)
        if ($end -le $start) { throw "Missing Habit adapter end $After" }
        $Text.Substring($start, $end - $start)
    }
    $inputCode = Get-HabitFragment $stage 'void ALumeStage::Inputs(' 'if(bExplorerClip&&'
    @(
        Get-HabitFragment $inputCode 'if (GuideOpen())' 'if (JustNow)'
        Get-HabitFragment $inputCode 'if (bLibrary && !Wild.Open' 'if(!Wild.Open&&LibraryInput(Button))'
        'if(!Wild.Open&&LibraryInput(Button))return;'
    ) | Set-Content -LiteralPath MenuInput.inl -Encoding utf8
    Get-HabitFragment $wild 'bool ALumeStage::LibraryInput(' '    if(Next==EKeys::Enter){' |
        Set-Content -LiteralPath LibraryInput.inl -Encoding utf8
    & $compiler @flags /TP /std:c++20 /EHsc /W4 "/I$out" "/I$root/Source/Lumenlife" /FeView.exe "$PSScriptRoot/View.cpp"
    if ($LASTEXITCODE) { throw 'Card compilation failed' }
    & ./View.exe | Tee-Object -FilePath View.log
    if ($LASTEXITCODE) { throw 'Card failed' }
} finally {
    $env:INCLUDE = $originalInclude
    $env:LIB = $originalLib
    $process.ProcessorAffinity = [IntPtr]$mask
    Pop-Location
}
