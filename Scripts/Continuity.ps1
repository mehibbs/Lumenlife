[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$Archive41)
$ErrorActionPreference='Stop'
$project=Split-Path $PSScriptRoot -Parent
$dir=Join-Path $project 'Saved\Continuity'
$zip=[IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $Archive41).Path)
try{
    foreach($entry in $zip.Entries){
        if($entry.FullName -notmatch '^Lumenlife/(Bridge/(Core/)?[a-zA-Z0-9_]+\.(c|h|inc)|Source/ThirdParty/Lumen/[a-zA-Z0-9_]+\.h)$'){continue}
        $target=Join-Path $dir "prior\$($Matches[1])"
        [IO.Directory]::CreateDirectory((Split-Path $target -Parent))|Out-Null
        [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$target,$true)
    }
}finally{$zip.Dispose()}
[IO.Directory]::CreateDirectory("$dir\prior\Tests")|Out-Null
[IO.Directory]::CreateDirectory("$dir\current")|Out-Null
Copy-Item -LiteralPath "$project\Tests\Continuity.c" -Destination "$dir\prior\Tests\Continuity.c" -Force
$oldInc=$env:INCLUDE
$oldLib=$env:LIB
try{
$finder=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Microsoft Visual Studio\Installer\vswhere.exe'
$vs=& $finder -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$ver=(Get-Content (Join-Path $vs 'VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt') -Raw).Trim()
$vc=Join-Path $vs "VC\Tools\MSVC\$ver"
$bin=Join-Path $vc 'bin\Hostx64\x64'
$kits=Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Windows Kits\10'
$sdk=Get-ChildItem "$kits\Include" -Directory|Where-Object {Test-Path "$($_.FullName)\ucrt\stdio.h"} |Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
$env:INCLUDE="$vc\include;$kits\Include\$sdk\ucrt;$kits\Include\$sdk\shared;$kits\Include\$sdk\um"
$env:LIB="$vc\lib\x64;$kits\Lib\$sdk\ucrt\x64;$kits\Lib\$sdk\um\x64"
    foreach($version in @('prior','current')){
        Push-Location (Join-Path $dir $version)
        try{
            [string[]]$flags=if($version -eq 'prior'){@('/DLUME_41','Tests\Continuity.c')}else{@("$project\Tests\Continuity.c")}
            & "$bin\cl.exe" /nologo /TC /std:c11 /O2 /fp:strict /MD /utf-8 /FeContinuity.exe @flags
            if($LASTEXITCODE){throw 'Continuity test compilation failed'}
            & .\Continuity.exe |Set-Content -Encoding ascii digest.csv
            if($LASTEXITCODE){throw 'Continuity test failed'}
        }finally{Pop-Location}
    }
}finally{$env:INCLUDE=$oldInc;$env:LIB=$oldLib}
$prev=Get-Content "$dir\prior\digest.csv"
$current=Get-Content "$dir\current\digest.csv"
if($prev.Count -ne 4201 -or $current.Count -ne $prev.Count){throw 'Missing observations'}
foreach($t in @(0,237,277,3500,4139)){
    $a=[IO.File]::ReadAllBytes("$dir\prior\shared-$t.bin")
    $b=[IO.File]::ReadAllBytes("$dir\current\shared-$t.bin")
    if(![System.Linq.Enumerable]::SequenceEqual[byte]($a,$b)){throw "Shared bytes differ at tick $t"}
    "PASS tick $t, $($a.Length) identical bytes"
}
for($t=0;$t -le 4200;$t++){if($prev[$t] -ne $current[$t]){break}}
"Shared digests agree in ticks 0..$($t-1). First different tick $t."
if($t -lt 4140 -or $t -gt 4200){throw 'Check the first coast divergence'}
