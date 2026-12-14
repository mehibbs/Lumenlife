# Build from pinned exports. Both phase probes are edited only in fresh
# scratch exports, after the plain builds and DLLs have finished.
$revisions=[ordered]@{
    r97='fb4f3cc089a2f5649204a9ba0d11eb055074f2b6'
    r100='41636a6a8af2a4efa2e5f9d9028e9a0fa25b7d82'
    r105='67ae7fcc883e28f4367bf40956a67c43b358826b'
    r106='36b2598e14a5622590cedf85b1d711e6f53f90de'
}
. "$PSScriptRoot/../Performance97/Session.ps1"

function Export-ReviewSource([string]$Dir,[string]$Ref,[string[]]$Extra){
    $paths='Bridge/LumenCore.c','Bridge/Core','Bridge/*.inc','Source/ThirdParty/Lumen/*.h'
    $paths+=$Extra
    $folder=(New-Item -ItemType Directory -Path $Dir).FullName
    & git -C $root archive --format=tar "--output=$folder.tar" $Ref -- @paths
    if($LASTEXITCODE){throw "Cannot export $Ref"}
    & tar.exe -xf "$folder.tar" -C $folder
    if($LASTEXITCODE){throw "Cannot extract $Ref"}
}
function Add-ReviewTimers([string]$Dir,[switch]$Materials){
    $Dir=(Resolve-Path -LiteralPath $Dir).Path
    $brain="$Dir/Bridge/Core/brain.h"
    $engine="$Dir/Bridge/Core/engine.c"
    Edit-Once $brain 'Mote *teacher=sense(a,sensors);' 'long long mark=stamp(); Mote *teacher=sense(a,sensors); sensing+=stamp()-mark; choices++;'
    Edit-Once $brain 'respond(a,sensors,teacher);' 'mark=stamp(); respond(a,sensors,teacher); learning+=stamp()-mark;'
    Edit-Once $engine 'senseGrid();' 'long long stage=stamp(); senseGrid(); gridTime+=stamp()-stage;'
    Edit-Once $engine 'int offset=s.n?pick(s.n):0;' 'stage=stamp(); int offset=s.n?pick(s.n):0;'
    $finish='if(s.materials.count)materials_end();'
    $body=if($Materials){"stage=stamp(); $finish haul+=stamp()-stage;"}else{$finish}
    Edit-Once $engine $finish "contacts+=stamp()-stage; $body"
}
function Build-ReviewC([string]$Name,[string]$Include,[string]$Source,[string[]]$Options){
    & $cc @cflags "/I$Include" "/Fo$Name.obj" "/Fe$Name" $Source @Options
    if($LASTEXITCODE){throw "Cannot compile $Name"}
}
function Get-ReviewFragment([string]$File,[string]$Pattern){
    $source=Get-Content -Raw -LiteralPath "r106/Source/Lumenlife/$File"
    $blocks=[regex]::Matches($source,"(?ms)$Pattern")
    if($blocks.Count -ne 1){throw "Cannot isolate the $File model"}
    return $blocks[0].Value
}
function New-ClockReader {
    foreach($name in 'CoreMinimal','Containers/ChunkedArray','Misc/Base64','Misc/CommandLine','Misc/Parse','Misc/Crc','Misc/FileHelper','Misc/Paths','HAL/FileManager'){
        New-Item -ItemType File -Force -Path "include/$name.h" | Out-Null
    }
    Get-ReviewFragment Places.cpp '^TSharedPtr<FPlaceView> FLumeClock::ReadPlaces\(\) const.*?^\}' |
        Set-Content include/ReadPlaces.inl
    Get-ReviewFragment LifeExplorer.h '^struct FLifeFilter.*?^struct FLifePage.*?^\};' |
        Set-Content include/FamilyModel.inl
    Get-ReviewFragment LifeExplorer.cpp '^int32 FLifeExplorer::Percent\(.*?^\}' |
        Set-Content include/Query.inl
    Get-ReviewFragment LifeQuery.cpp '^namespace\r?\n\{.*\z' | Add-Content include/Query.inl
    Get-ReviewFragment ExplorerTiming.inl '^    static constexpr int32 Count=150000.*?;' |
        Set-Content include/Synthetic.inl
    Get-ReviewFragment ExplorerTiming.inl '^    FExplorerSample\(\).*?^    \}' |
        Add-Content include/Synthetic.inl
    Copy-Item r106/Tests/ShoreReplay/Standalone.h include/Standalone.h
    $adapter=(Resolve-Path include/Standalone.h).Path
    Edit-Once $adapter 'struct FMath{' "constexpr int32 MAX_int32=INT_MAX; struct FMath{ static float RoundHalfToEven(float V){return std::nearbyint(V);}"
    Edit-Once $adapter 'void AddDefaulted(){' 'void Init(T V,int N){this->assign(N,V);} void Swap(int A,int B){std::swap((*this)[A],(*this)[B]);} void AddDefaulted(){'
    Edit-Once $adapter 'enum class ESearchCase {CaseSensitive};' 'enum class ESearchCase {CaseSensitive,IgnoreCase};'
    Edit-Once $adapter 'using std::string::string;' 'using std::string::string;
    FString TrimStartAndEnd() const{assert(empty());return {};}
    int Compare(const FString&)const{assert(false);return 0;}
    bool Contains(const FString&,ESearchCase)const{assert(false);return false;}'
    & $cc @cflags /Ir106 /c /FoClockCore.obj "$PSScriptRoot/Core.c"
    if($LASTEXITCODE){throw 'Clock core build failed'}
    & $cc /nologo /std:c++17 /EHsc /O2 /fp:strict /MD /utf-8 /W4 /WX /Iinclude /Ir106/Source/ThirdParty/Lumen /Ir106/Source/Lumenlife /FoClock.obj /FeClock107.exe "$PSScriptRoot/Clock.cpp" ClockCore.obj Crypt32.lib Psapi.lib Legacy97.lib Prior105.lib
    if($LASTEXITCODE){throw 'Clock reader build failed'}
    $test=New-Item -ItemType Directory -Path ('Smoke-'+[guid]::NewGuid().ToString('N').Substring(0,8))
    Push-Location -LiteralPath $test.FullName
    try {
        & ../Clock107.exe check
        if($LASTEXITCODE){throw 'Clock smoke failed'}
    } finally {Pop-Location}
}
function New-ReviewTools([string]$Bin){
    $pf=[Environment]::GetFolderPath('ProgramFilesX86')
    $vs=& "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if(!$vs){throw 'Install MSVC Desktop C++ tools'}
    $version=(Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc="$vs/VC/Tools/MSVC/$version"
    $kits="$pf/Windows Kits/10"
    $sdk=Get-ChildItem "$kits/Include" -Directory | Where-Object {Test-Path "$($_.FullName)/ucrt/stdio.h"} |
        Sort-Object {[version]$_.Name} -Descending | Select-Object -First 1 -ExpandProperty Name
    if(!$sdk){throw 'Install a Windows SDK'}
    $oldInc=$env:INCLUDE
    $oldLib=$env:LIB
    Push-Location -LiteralPath $Bin
    try {
        $env:INCLUDE="$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB="$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        $cc="$vc/bin/Hostx64/x64/cl.exe"
        $cflags='/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8'
        Export-ReviewSource r97 $revisions.r97 @('Tests/Performance97/Native.c')
        Export-ReviewSource r100 $revisions.r100
        Export-ReviewSource r105 $revisions.r105
        Export-ReviewSource r106 $revisions.r106 @('Tests/Tools','Tests/Performance100/FramesNative.c',
            'Tests/ShoreReplay/Standalone.h','Source/Lumenlife')
        Build-ReviewC Legacy97.dll r97 "$PSScriptRoot/../Performance100/NativeCore.c" @('/LD','/DREFERENCE')
        Build-ReviewC Legacy100.dll r100 "$PSScriptRoot/../Performance100/NativeCore.c" @('/LD')
        Build-ReviewC Prior105.dll r105 "$PSScriptRoot/Core.c" @('/LD','/DENTRY=native105')
        Build-ReviewC Final106.dll r106 "$PSScriptRoot/Core.c" @('/LD','/DENTRY=native106')
        Build-ReviewC Plain97.exe r97 r97/Tests/Performance97/Native.c
        Add-ReviewTimers r97
        Build-ReviewC Profile97.exe r97 r97/Tests/Performance97/Native.c @('/DPHASES')
        $libs='/link','Legacy97.lib','Prior105.lib','Final106.lib'
        Build-ReviewC Windows107.exe r106 "$PSScriptRoot/Native.c" $libs
        Build-ReviewC Poses107.exe r106 "$PSScriptRoot/../Performance101/Native.c" @('/link','Legacy100.lib')
        Build-ReviewC Dense107.exe r106 "$PSScriptRoot/Dense.c"
        Export-ReviewSource phases $revisions.r106
        Add-ReviewTimers phases -Materials
        Build-ReviewC Stages107.exe phases "$PSScriptRoot/Native.c" (@('/DPHASES')+$libs)
        & ./Windows107.exe check
        if($LASTEXITCODE){throw 'Untimed windows failed'}
        & ./Stages107.exe check
        if($LASTEXITCODE){throw 'Untimed markers failed'}
        & ./Dense107.exe check
        if($LASTEXITCODE){throw 'Untimed geometry failed'}
        & ./Poses107.exe ready load
        if($LASTEXITCODE){throw 'Rule 101 unavailable'}
        New-ClockReader
        [ordered]@{revisions=$revisions;msvc=$version;sdk=$sdk} | ConvertTo-Json | Set-Content -LiteralPath Build.json
    } finally {
        $env:INCLUDE=$oldInc
        $env:LIB=$oldLib
        Pop-Location
    }
}
