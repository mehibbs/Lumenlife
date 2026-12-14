# Exercise the production scheduler with no process launcher or host query.
function Test-ReturnSchedule {
    $out = (New-Item -ItemType Directory -Path "$out/Schedule").FullName
    $queue = foreach ($pass in 1,2) {
        foreach ($round in 1..4) {
            foreach ($cell in '112-91638-1','112-91932-1','3-91638-1','3-91932-1','101-91638-10') {
                [ordered]@{pass=$pass; round=$round; cell=$cell}
            }
        }
    }
    $queue | ConvertTo-Json | Set-Content -LiteralPath "$out/Queue.json"
    function Invoke-ReturnPair($Job) { "$($Job.pass)-$($Job.round)-$($Job.cell)" }
    $Priority = $true
    $Round = 0
    $selected = @(Invoke-ReturnPass 1)
    if ($selected.Count -ne 16 -or $selected[0] -ne '1-1-112-91638-1') { throw 'Priority scope failed' }
    $Round = 3
    $Priority = $false
    $Cells = '3-91638-1,101-91638-10'
    $selected = @(Invoke-ReturnPass 2)
    if ($selected.Count -ne 2 -or $selected[-1] -ne '2-3-101-91638-10') { throw 'Repeat filter failed' }
    $Cells = ''
    $Round = 0
    if (@(Invoke-ReturnPass 1).Count -ne 20) { throw 'Batch scope failed' }
}
Test-ReturnSchedule
Write-Host 'PASS PowerShell queue, priority, cell and round selection. Synthetic files only.'

function Test-ReturnSeal {
    $fixtures = $out
    $out = "$fixtures/Seal"
    $Prior = "$fixtures/A"
    $Candidate = "$fixtures/B"
    $Taste = "$fixtures/Taste.csv"
    $Operator = 'fixture'
    $tasteHash = (Get-FileHash -LiteralPath $Taste).Hash
    function Get-DeliveryHead { 'fixture' }
    function Get-DeliveryHost {
        [ordered]@{power='fixture/Online'; video=@([ordered]@{Name='fixture'; DriverVersion='1'})}
    }
    function Get-FrameBinary($Path) { (Resolve-Path -LiteralPath "$Path/Lumenlife/Binaries/fixture.txt").Path }
    function New-ReturnReference($Folder) {
        Copy-Item -LiteralPath "$fixtures/Endpoints.csv" -Destination $Folder
        New-Item -ItemType Directory -Path "$Folder/Bin" | Out-Null
        foreach ($name in 'NativeFrames.exe','FrameCore.dll','Build.json') {
            Set-Content -LiteralPath "$Folder/Bin/$name" -Value 'synthetic digest fixture'
        }
    }
    $expected = $releases
    $releases = [ordered]@{}
    foreach ($arm in 'A','B') {
        $path = "$fixtures/$arm"
        foreach ($name in 'Engine','Lumenlife/Content','Lumenlife/Binaries') {
            New-Item -ItemType Directory -Path "$path/$name" | Out-Null
            Set-Content -LiteralPath "$path/$name/fixture.txt" -Value $arm
        }
        Set-Content -LiteralPath "$path/Lumenlife/Binaries/other.txt" -Value 'fixture'
        $releases[$arm] = @{revision=$expected[$arm].revision; shipping=(Get-FileHash (Get-FrameBinary $path)).Hash}
    }
    New-ReturnSession
    Confirm-ReturnSession -Launch | Out-Null
    Add-Content -LiteralPath "$Prior/Engine/fixture.txt" -Value 'changed'
    try {
        Confirm-ReturnSession -Launch | Out-Null
        throw 'Changed cook accepted'
    } catch {
        if ($_.Exception.Message -notlike '*cook changed*') { throw }
    }
    Add-Content -LiteralPath "$out/Endpoints.csv" -Value 'changed'
    try {
        Confirm-ReturnSession | Out-Null
        throw 'Changed native table accepted'
    } catch {
        if ($_.Exception.Message -notlike '*Changed input Endpoints.csv*') { throw }
    }
}
Test-ReturnSeal
Write-Host 'PASS synthetic host, archive and native seals, changed cook and changed table rejection.'

# Exercise the PowerShell/Node boundary with a fake process and an empty
# host. Neither target is an executable. The first pair has a noisy poll.
function Test-ReturnPair {
    $fixtures = $out
    $out = (New-Item -ItemType Directory -Path "$fixtures/Pair").FullName
    New-Item -ItemType Directory -Path "$out/Attempts" | Out-Null
    foreach ($name in 'Endpoints.csv','Taste.csv') {
        Copy-Item -LiteralPath "$fixtures/$name" -Destination $out
    }
    $packages = @{}
    foreach ($arm in 'A','B') {
        $stub = "$out/$arm.txt"
        Set-Content -LiteralPath $stub -Value $arm
        $packages[$arm] = @{windows=$stub; shipping=(Get-FileHash -LiteralPath $stub).Hash}
    }
    $seal = @{machine=@{power='fixture'}; flags=$commonFlags; packages=$packages}
    $seal | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$out/Seal.json"
    function Wait-DeliverySlot {}
    function Get-FrameBinary($Path) { $Path }
    function Get-DeliveryPower { 'fixture' }
    function Get-FrameAmbient { 'fixture' }
    function Get-FrameCompetition([int]$Own = 0) {
        if ($Own -and $attempt -eq 1 -and !$Job.reverse -and $Arm -eq 'A') { 'synthetic overlap' }
    }
    function Start-Process($FilePath, $WorkingDirectory, $ArgumentList, $WindowStyle, [switch]$PassThru) {
        if (!$FilePath.EndsWith('.txt') -or $WindowStyle -ne 'Hidden') { throw 'Wrong synthetic target' }
        if ('-RenderOffscreen' -notin $ArgumentList -or '-UseFixedTimeStep' -notin $ArgumentList) {
            throw 'Missing frame flags'
        }
        Copy-Item -LiteralPath "$fixtures/Attempts/1-1-112-91638-1-3/$Arm/Saved" -Destination $dir -Recurse
        $stub = [pscustomobject]@{
            Id=7; HasExited=$false; ExitCode=0; PeakWorkingSet64=1L; PrivateMemorySize64=2L; Polled=$false
        }
        $stub | Add-Member ScriptMethod WaitForExit {
            if (!$args.Count) { return }
            $done = $this.Polled
            $this.Polled = $true
            return $done
        }
        $stub | Add-Member ScriptMethod Refresh {}
        $stub | Add-Member ScriptMethod Dispose {}
        return $stub
    }
    $Priority = $false
    $Cells = '112-91638-1'
    $Round = 1
    Invoke-ReturnReport report
    Invoke-ReturnPass 1
    Invoke-ReturnReport report
    Invoke-ReturnPass 1
    $status = Get-Content -LiteralPath "$out/Status.json" -Raw | ConvertFrom-Json
    $attempts = @(Get-ChildItem -LiteralPath "$out/Attempts" -Directory)
    if ($status.firstPassPairs -ne 1 -or $status.replacementChecks -ne 1 -or $status.rejectedAttempts -ne 1 -or $attempts.Count -ne 3) {
        throw 'Whole pair replacement or resume failed'
    }
    Invoke-ReturnReport noise '1-1-112-91638-1-2' 'fixture process detected after review'
    Invoke-ReturnReport report
    $jobs = Get-Content -LiteralPath "$out/Queue.json" -Raw | ConvertFrom-Json
    if ($jobs[0].attempt -ne 3) { throw 'Late exclusion failed' }
}
Test-ReturnPair
Write-Host 'PASS synthetic launch metadata, full replacement pair, resume and late exclusion.'
