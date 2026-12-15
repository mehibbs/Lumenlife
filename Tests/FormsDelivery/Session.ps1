. "$PSScriptRoot/../NativeExport.ps1"

function Get-DeliveryHead([string]$Candidate){
    $head=git -C $Candidate rev-parse --verify HEAD
    if($LASTEXITCODE -or $head -cnotmatch '^[a-f0-9]{40}$'){throw 'Missing candidate commit'}
    $dirty=git -C $Candidate status --porcelain
    if($LASTEXITCODE -or $dirty){throw 'Use a clean candidate checkout'}
    return $head
}
function Test-DeliveryRoute([string]$Candidate){
    $stage=Get-Content -LiteralPath "$Candidate/Source/Lumenlife/Landfall.cpp" -Raw
    $clock=Get-Content -LiteralPath "$Candidate/Source/Lumenlife/LumeClock.h" -Raw
    if(!$stage.Contains('LumeEndlessForms') -or !$stage.Contains(' | blueprint %u') -or
       !$clock.Contains('BlueprintHash(')){throw 'Candidate needs the Forms launch route, clock hash and Shipping suffix'}
}
function Get-DeliveryCook([string]$Windows){
    # Fingerprint the exact three trees copied to the probe, excluding only
    # the separately sealed inner game executable.
    $exe=Get-FrameBinary $Windows
    $lines=foreach($name in 'Engine','Lumenlife/Binaries','Lumenlife/Content'){
        $files=@(Get-ChildItem -LiteralPath "$Windows/$name" -File -Recurse -Force | Sort-Object FullName)
        if(!$files.Count){throw "Missing package files in $name"}
        foreach($file in $files){
            if($file.FullName -eq $exe){continue}
            $relative=[IO.Path]::GetRelativePath($Windows,$file.FullName).Replace('\','/')
            $relative+' '+(Get-FileHash -LiteralPath $file.FullName).Hash
        }
    }
    $bytes=[Text.Encoding]::UTF8.GetBytes(($lines -join [char]10))
    return [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))
}
function Get-DeliveryInputs([string]$Out){
    $inputs=[ordered]@{}
    $local=Get-ChildItem -LiteralPath $PSScriptRoot -File | Where-Object Extension -In '.ps1','.inl','.cjs' | Sort-Object Name
    foreach($file in $local){$inputs[$file.Name]=(Get-FileHash -LiteralPath $file.FullName).Hash}
    foreach($path in '../NativeExport.ps1','../Performance97/Session.ps1','../Performance100/FramesSession.ps1',
        '../Performance100/LiveCore.c','../Performance100/LiveTrace.h','../../Notes/Data/10.7/Frames/Endpoints.csv'){
        $inputs[$path]=(Get-FileHash -LiteralPath "$PSScriptRoot/$path").Hash
    }
    foreach($name in 'Plan.json','Endpoints.csv'){$inputs[$name]=(Get-FileHash -LiteralPath "$Out/$name").Hash}
    return $inputs
}
function Test-DeliveryInputs([string]$Out,$Seal){
    $inputs=Get-DeliveryInputs $Out
    if($inputs.Count -ne $Seal.inputs.Count){throw 'Changed harness input count'}
    foreach($key in $inputs.Keys){
        if($inputs[$key] -cne $Seal.inputs[$key]){throw "Changed input $key"}
    }
}
function Test-DeliveryPackage([string]$Windows,[string]$Shipping,[string]$Cook){
    if((Get-FileHash -LiteralPath (Get-FrameBinary $Windows)).Hash -ne $Shipping -or
       (Get-DeliveryCook $Windows) -ne $Cook){throw 'Shipping binary or cook changed'}
}
function Test-DeliverySession([string]$Out,$Seal){
    Test-DeliveryInputs $Out $Seal
    if((Get-DeliveryHead $Seal.candidate) -cne $Seal.head){throw 'Candidate HEAD changed'}
    $native=Get-DeliveryNative $Seal.candidate $Seal.nativeTag
    if($native.manifest -cne $Seal.native.manifest){throw 'Native reader seal changed'}
    Test-DeliveryPackage $Seal.windows $Seal.shipping $Seal.cook
}
function Get-DeliveryNative([string]$Candidate,[string]$NativeTag){
    $base="$Candidate/Saved/BlueprintPerformance/$NativeTag"
    $manifest=Get-Content -LiteralPath "$base/Seal.json" -Raw | ConvertFrom-Json -AsHashtable
    if($manifest.build.candidate -cnotmatch '^[a-f0-9]{40}$'){throw 'Missing native source revision'}
    $paths = Get-NativeSourcePaths
    git -C $Candidate diff --quiet $manifest.build.candidate HEAD -- @paths
    if($LASTEXITCODE){throw 'Native sources differ between the candidate and reference reader'}
    foreach($file in 'Reader110.exe','Prior106.dll','Candidate110.dll','Build.json'){
        if((Get-FileHash -LiteralPath "$base/Bin/$file").Hash -cne $manifest.binaries[$file]){
            throw "Changed native binary $file"
        }
    }
    $readerInputs = 'Check.cjs','Blueprint.csv','Reader.c','Checkpoints.h','../Performance100/LiveTrace.h'
    # Earlier candidate checkouts and their reader seals predate the shared exporter.
    if ($manifest.tests.Contains('../NativeExport.ps1') -or (Test-Path -LiteralPath "$Candidate/Tests/NativeExport.ps1")) {
        $readerInputs += '../NativeExport.ps1'
    }
    foreach($name in $readerInputs){
        if((Get-FileHash -LiteralPath "$Candidate/Tests/BlueprintPerformance/$name").Hash -cne $manifest.tests[$name]){
            throw "Changed native reader input $name"
        }
    }
    return [ordered]@{revision=$manifest.build.candidate;reader=$manifest.binaries['Reader110.exe'];
        manifest=(Get-FileHash -LiteralPath "$base/Seal.json").Hash}
}
function New-DeliverySession([string]$Out,[string]$Candidate,[string]$Windows,[string]$NativeTag,[string]$ShippingSHA256){
    $head=Get-DeliveryHead $Candidate
    Test-DeliveryRoute $Candidate
    $exe=Get-FrameBinary $Windows
    $digest=(Get-FileHash -LiteralPath $exe).Hash
    if($ShippingSHA256 -and $ShippingSHA256 -ne $digest){throw 'Shipping digest differs from supplied SHA-256'}
    $native="$Candidate/Saved/BlueprintPerformance/$NativeTag"
    $source="$native/Endpoints.csv"
    if(!(Test-Path -LiteralPath $source -PathType Leaf)){throw "Run BlueprintPerformance Endpoints first for $NativeTag"}
    $reader=Get-DeliveryNative $Candidate $NativeTag
    & node "$Candidate/Tests/BlueprintPerformance/Check.cjs" $native Endpoints
    if($LASTEXITCODE){throw 'The native launch reference failed its own checks'}
    New-Item -ItemType Directory -Path $Out | Out-Null
    Copy-Item -LiteralPath $source -Destination "$Out/Endpoints.csv"
    & node "$PSScriptRoot/Report.cjs" endpoints $Out
    if($LASTEXITCODE){throw 'Invalid native endpoints'}
    & node "$PSScriptRoot/Report.cjs" plan | Set-Content -LiteralPath "$Out/Plan.json" -Encoding utf8
    if($LASTEXITCODE){throw 'Cannot create launch plan'}
    $seal=[ordered]@{head=$head;candidate=$Candidate;windows=$Windows;nativeTag=$NativeTag;
        native=$reader;shipping=$digest;cook=Get-DeliveryCook $Windows;inputs=Get-DeliveryInputs $Out}
    $seal | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$Out/Seal.json" -Encoding utf8
    Write-Host "Sealed candidate $head with Shipping $digest"
}
