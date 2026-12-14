# Synthetic seals exercise the actual Prepare/resume checks. All package
# entries contain plain text. No native reader or game runs in this phase.
$out = (New-Item -ItemType Directory -Path "$base/Check129-$([guid]::NewGuid().ToString('N').Substring(0,10))").FullName
Write-Host "Candidate controls in $out"
& node "$PSScriptRoot/Check129.cjs" $out
if ($LASTEXITCODE) { throw 'Candidate controls failed' }

function Test-TargetSeal {
    $fixtures = $out
    $CandidateCommit = git -C $root rev-parse HEAD
    $Taste = "$fixtures/Taste.csv"
    Set-Content -LiteralPath $Taste -Value 'synthetic'
    $tasteHash = (Get-FileHash -LiteralPath $Taste).Hash
    $Operator = 'fixture'
    function Get-DeliveryHead { $CandidateCommit }
    function Get-DeliveryHost { [ordered]@{power='fixture/Online'} }
    function Get-FrameBinary($Path) { (Resolve-Path -LiteralPath "$Path/Lumenlife/Binaries/fixture.txt").Path }
    function New-ReturnReference($Folder) {
        New-Item -ItemType Directory -Path "$Folder/Bin" | Out-Null
        foreach ($name in 'Endpoints.csv','Bin/NativeFrames.exe','Bin/FrameCore.dll','Bin/Build.json') {
            Set-Content -LiteralPath "$Folder/$name" -Value 'synthetic'
        }
    }
    $manifest = 'fixture'
    function Get-ReturnRuntime([string]$Commit) { [ordered]@{revision=$Commit; manifest=$manifest} }
    $archives = @{}
    foreach ($version in '11.2','12.8','12.9') {
        $path = "$fixtures/Stub$version"
        foreach ($name in 'Engine','Lumenlife/Content','Lumenlife/Binaries') {
            New-Item -ItemType Directory -Path "$path/$name" | Out-Null
            Set-Content -LiteralPath "$path/$name/fixture.txt" -Value $version
        }
        $archives[$version] = @{revision=$CandidateCommit; shipping=(Get-FileHash (Get-FrameBinary $path)).Hash}
    }
    $Candidate = "$fixtures/Stub12.9"
    $CandidateSHA256 = $archives['12.9'].shipping
    $archives.Remove('12.9')
    foreach ($Baseline in '11.2','12.8') {
        $Prior = "$fixtures/Stub$Baseline"
        $out = "$fixtures/Seal$Baseline"
        New-TargetSession
        $sealed = Confirm-TargetSession -Launch
        if ($sealed.packages.A.shipping -cne $archives[$Baseline].shipping -or
            $sealed.packages.B.shipping -cne $CandidateSHA256 -or $sealed.target.baseline -cne $Baseline) {
            throw 'Wrong matched arms'
        }
    }
    $manifest = 'unexpected'
    try {
        Confirm-TargetSession -Launch | Out-Null
        throw 'Changed runtime accepted'
    } catch {
        if ($_.Exception.Message -notlike 'Changed candidate*') { throw }
    }
    $manifest = 'fixture'
    foreach ($missing in @(@('',$CandidateSHA256),@($CandidateCommit,''))) {
        try {
            Get-ReturnTarget '11.2' $missing[0] $missing[1] | Out-Null
            throw 'Missing identity accepted'
        } catch {
            if ($_.Exception.Message -notlike 'Supply both*') { throw }
        }
    }
    Add-Content -LiteralPath (Get-FrameBinary $Candidate) -Value 'changed'
    try {
        Confirm-TargetSession -Launch | Out-Null
        throw 'Changed runtime binary accepted'
    } catch {
        if ($_.Exception.Message -notlike '*cook changed*') { throw }
    }
    $out = "$fixtures/WrongHash"
    try {
        New-TargetSession
        throw 'Mismatched shipping hash accepted'
    } catch {
        if ($_.Exception.Message -notlike 'Wrong Shipping binary for B') { throw }
    }
}
Test-TargetSeal
Write-Host 'PASS matched candidate and baseline seals, incomplete pair, changed runtime and binary rejection.'
