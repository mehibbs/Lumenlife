# Only Prepare builds the two untimed native paths. The same core sources
# are present at both release revisions. No engine build is involved.
$releases = [ordered]@{
    A = @{revision='fd348106f1b93b7316aa60c3228fb56a014cbb56'
          shipping='67C15CF45F41C7A6324D99AA07D48BC9308358B8EEB5AA05E88E59825BDDD973'}
    B = @{revision='4421df7ddc94018860e739acc1858b9cae1a80c1'
          shipping='847ECF550774282173B389110F96D41D61160C36AC41F4A6C0B66807A0A60B12'}
}
$tasteHash = '0A1DB8ECEB13C8D22F91BB26D6F79C9B9DCAE66E0E82907AD99DC5B8717EE35C'
$commonFlags = '-RenderOffscreen','-NoVSync','-NoSplash','-ForceRes','-ResX=1920','-ResY=1080',
    '-windowed','-Unattended','-NoCrashDialog','-NoLoadingScreen','-NoScreenMessages','-NoSound','-UseFixedTimeStep'

function New-ReturnReference([string]$Folder) {
    $bin = (New-Item -ItemType Directory -Path "$Folder/Bin").FullName
    $pf = [Environment]::GetFolderPath('ProgramFilesX86')
    $vs = & "$pf/Microsoft Visual Studio/Installer/vswhere.exe" -products * -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'MSVC Desktop C++ tools required' }
    $version = (Get-Content "$vs/VC/Auxiliary/Build/Microsoft.VCToolsVersion.default.txt" -Raw).Trim()
    $vc = "$vs/VC/Tools/MSVC/$version"
    $kits = "$pf/Windows Kits/10"
    $sdk = Get-ChildItem "$kits/Include" -Directory | Where-Object { Test-Path "$($_.FullName)/ucrt/stdio.h" } |
        Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1 -ExpandProperty Name
    if (!$sdk) { throw 'Windows SDK required' }
    $inc = $env:INCLUDE
    $lib = $env:LIB
    Push-Location -LiteralPath $bin
    try {
        $env:INCLUDE = "$vc/include;$kits/Include/$sdk/ucrt;$kits/Include/$sdk/shared;$kits/Include/$sdk/um"
        $env:LIB = "$vc/lib/x64;$kits/Lib/$sdk/ucrt/x64;$kits/Lib/$sdk/um/x64"
        $cc = "$vc/bin/Hostx64/x64/cl.exe"
        $flags = '/nologo','/TC','/std:c11','/O2','/fp:strict','/MD','/utf-8','/cgthreads1','/WX',"/I$root"
        & $cc @flags /LD /DENTRY=frameCore /FeFrameCore.dll "$PSScriptRoot/../BlueprintPerformance/Adapter.c"
        if ($LASTEXITCODE) { throw 'Reference DLL compilation failed' }
        & $cc @flags /FeNativeFrames.exe "$PSScriptRoot/Reader.c" /link FrameCore.lib
        if ($LASTEXITCODE) { throw 'Reference reader compilation failed' }
        [ordered]@{msvc=$version; sdk=$sdk; flags=$flags} | ConvertTo-Json | Set-Content Build.json
        & "$bin/NativeFrames.exe" > "$Folder/Endpoints.csv"
        if ($LASTEXITCODE) { throw 'Independent native endpoints failed' }
    } finally {
        $env:INCLUDE = $inc
        $env:LIB = $lib
        Pop-Location
    }
}

function Get-ReturnInputs([string]$Folder) {
    $inputs = [ordered]@{}
    foreach ($file in 'Run.ps1','Session.ps1','Measure.ps1','Report.cjs','Frames.cjs','Reader.c',
        '../Performance100/FramesSession.ps1','../Performance100/NativeApi.h','../BlueprintPerformance/Adapter.c',
        '../FormsDelivery/Common.cjs','../FormsDelivery/Session.ps1','../FormsDelivery/Measure.ps1',
        '../../Notes/Data/11.0/Performance/Native/Endpoints.csv') {
        $inputs[$file] = (Get-FileHash -LiteralPath "$PSScriptRoot/$file").Hash
    }
    foreach ($file in 'Taste.csv','Endpoints.csv','Bin/NativeFrames.exe','Bin/FrameCore.dll','Bin/Build.json') {
        $inputs[$file] = (Get-FileHash -LiteralPath "$Folder/$file").Hash
    }
    return $inputs
}

function New-ReturnSession {
    $head = Get-DeliveryHead $root
    foreach ($release in $releases.Values) {
        git -C $root diff --quiet $release.revision HEAD -- Bridge Source/ThirdParty/Lumen
        if ($LASTEXITCODE) { throw 'Native sources differ between release and reference' }
    }
    if ((Get-FileHash -LiteralPath $Taste).Hash -cne $tasteHash) { throw 'Wrong prior 11.2 reference' }
    $packages = [ordered]@{}
    foreach ($arm in 'A','B') {
        $path = if ($arm -eq 'A') { $Prior } else { $Candidate }
        $windows = (Resolve-Path -LiteralPath $path).Path
        $digest = (Get-FileHash -LiteralPath (Get-FrameBinary $windows)).Hash
        if ($digest -cne $releases[$arm].shipping) { throw "Wrong Shipping binary for $arm" }
        $packages[$arm] = [ordered]@{
            windows=$windows
            revision=$releases[$arm].revision
            shipping=$digest
            cook=Get-DeliveryCook $windows
        }
    }
    $machine = Get-DeliveryHost
    if ($machine.power -notlike '*/Online') { throw 'Connect host to power' }
    New-Item -ItemType Directory -Path "$out/Attempts" | Out-Null
    Copy-Item -LiteralPath $Taste -Destination "$out/Taste.csv"
    New-ReturnReference $out
    $record = [ordered]@{
        head=$head
        operator=$Operator
        machine=$machine
        packages=$packages
        flags=$commonFlags
        inputs=Get-ReturnInputs $out
    }
    $record | ConvertTo-Json -Depth 7 | Set-Content -LiteralPath "$out/Seal.json"
    (Get-FileHash -LiteralPath "$out/Seal.json").Hash | Set-Content -LiteralPath "$out/Seal.sha256"
}

function Confirm-ReturnSession([switch]$Launch) {
    $file = "$out/Seal.json"
    $hash = (Get-FileHash -LiteralPath $file).Hash
    if ($hash -cne (Get-Content -LiteralPath "$out/Seal.sha256" -Raw).Trim()) { throw 'Changed seal' }
    $record = Get-Content -LiteralPath $file -Raw | ConvertFrom-Json -AsHashtable
    $inputs = Get-ReturnInputs $out
    foreach ($key in $inputs.Keys) {
        if ($inputs[$key] -cne $record.inputs[$key]) { throw "Changed input $key" }
    }
    if ($inputs['Taste.csv'] -cne $tasteHash) { throw 'Wrong 11.2 reference digest' }
    if ($Launch) {
        foreach ($arm in 'A','B') {
            $package = $record.packages[$arm]
            if ($package.shipping -cne $releases[$arm].shipping) { throw 'Unrecognised archive' }
            Test-DeliveryPackage $package.windows $package.shipping $package.cook
        }
        $current = Get-DeliveryHost | ConvertTo-Json -Depth 6 -Compress
        if ($current -cne ($record.machine | ConvertTo-Json -Depth 6 -Compress)) { throw 'Changed host or power' }
    }
    return $record
}
