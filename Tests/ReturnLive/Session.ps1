# Keep the exported sources, native reader, diagnostic cook and original
# packages distinct. Never infer the release binary's provenance from a run.
function Get-ReturnInputs([string]$Out) {
    $hashes = [ordered]@{}
    foreach ($name in 'Plan.json','Fixture.csv','Toolchain.json','ReturnReader.exe','ReturnFixture.exe',
        'Probe/Lumenlife.uproject','Probe/LiveCore.c') {
        $hashes[$name] = (Get-FileHash -LiteralPath "$Out/$name").Hash
    }
    foreach ($name in 'Probe/Config','Probe/Source','Probe/Bridge') {
        $files = Get-ChildItem -LiteralPath "$Out/$name" -File -Recurse -Force | Sort-Object FullName
        foreach ($file in $files) {
            $hashes[[IO.Path]::GetRelativePath($Out, $file.FullName)] = (Get-FileHash -LiteralPath $file.FullName).Hash
        }
    }
    $hashes | ConvertTo-Json -Compress
}

function Test-ReturnCode {
    if ((git -C $root cat-file -t v12.8) -cne 'tag' -or
        (git -C $root rev-parse 'v12.8^{}') -cne $release) { throw '12.8 release identity changed' }
    git -C $root diff --quiet $release -- Source Bridge Config Lumenlife.uproject Tests/Performance97 Tests/Performance100 Tests/FormsDelivery Tests/TasteDelivery Tests/ShoreReplay
    if ($LASTEXITCODE) { throw 'Use the unmodified 12.8 runtime and historical test sources' }
}

function Confirm-ReturnSession {
    Test-ReturnCode
    if ($seal.release -cne $release -or $seal.head -cne (Get-DeliveryHead $root) -or
        $seal.inputs -cne (Get-ReturnInputs $out)) { throw 'Changed export, plan, checkout or toolchain' }
    Test-DeliveryPackage $seal.windows $candidateHash $seal.cook
    if ((Get-FileHash -LiteralPath (Get-FrameBinary $seal.prior)).Hash -cne $priorHash) {
        throw 'Changed prior executable'
    }
}

function Confirm-ReturnBuild {
    if ($build.release -cne $release -or $build.original -cne $candidateHash -or
        $build.shipping -eq $candidateHash -or $build.seal -cne (Get-FileHash -LiteralPath "$out/Seal.json").Hash) {
        throw 'Wrong diagnostic identity'
    }
    Test-DeliveryPackage "$out/Probe/Windows" $build.shipping $seal.cook
}

function Invoke-ReturnWindows {
    $exe = Get-FrameBinary "$out/Probe/Windows"
    $jobs = Get-Content -LiteralPath "$out/Plan.json" -Raw | ConvertFrom-Json
    $folder = (New-Item -ItemType Directory -Path "$out/Live").FullName
    $machine = Get-DeliveryHost
    $machine | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$folder/Host.json"
    if ($machine.power -notlike '*/Online') { throw 'Run on a powered host' }
    $sequence = 0
    foreach ($job in $jobs) {
        foreach ($attempt in 1..3) {
            $name = "$($job.id)-$attempt"
            Wait-DeliverySlot
            Get-Process | Select-Object ProcessName,Id,CPU | Export-Csv -LiteralPath "$folder/$name-before.csv"
            Write-Output "Trial $name, rule $($job.rule), sea $($job.seed), $($job.speed)x, $($job.seconds) s"
            ++$sequence
            $overlap = Invoke-DeliveryTrial $job $folder $exe $build.shipping $sequence $attempt $machine.power
            Get-Process | Select-Object ProcessName,Id,CPU | Export-Csv -LiteralPath "$folder/$name-after.csv"
            $dir = "$folder/$name"
            $states = @(Import-Csv -LiteralPath "$dir/Saved/LiveState.csv")
            if ($states.Count -ne 3 -or $states[-1].event -cne 'finish' -or
                [int]$states[-1].rule -ne $job.rule -or [int]$states[-1].seed -ne $job.seed -or
                [double]$states[-1].speed -ne $job.speed -or [double]$states[-1].elapsed -lt $job.seconds -or
                (Get-Content -LiteralPath "$dir/Saved/LiveDone.txt" -Raw).Trim() -cne 'LUMEN_RETURN_128') {
                throw "Incomplete window in $name"
            }
            $saves = @(Get-ChildItem -LiteralPath "$dir/Saved" -Recurse -File -Filter '*.lumen' | Sort-Object Name)
            $hashes = @($saves | ForEach-Object { (Get-FileHash -LiteralPath $_.FullName).Hash })
            ConvertTo-Json -InputObject $hashes | Set-Content -LiteralPath "$dir/Saves.json"
            if (!$overlap) { break }
            if ($attempt -eq 3) { throw "Three contaminated attempts at $name. Keep all evidence." }
            Write-Warning "Overlap in $name. Retaining the original window and retrying the entire process."
        }
    }
}

function New-ReturnReplays {
    # All games must end before running even the first independent reader.
    foreach ($trial in Get-ChildItem -LiteralPath "$out/Live" -Directory | Sort-Object Name) {
        $dir = $trial.FullName
        $last = (Import-Csv -LiteralPath "$dir/Saved/LiveState.csv")[-1]
        $end = [int]$last.tick
        if ($end -le 9600 -or $end -gt 116080) { throw "Bad end tick in $dir" }
        $files = @(Get-ChildItem -LiteralPath "$dir/Saved" -Recurse -File -Filter '*.lumen' | Sort-Object Name)
        $dates = @($files | ForEach-Object { [int](Get-Content -LiteralPath $_.FullName -Raw | ConvertFrom-Json).tick } | Sort-Object)
        if ($dates.Count -gt 2) { throw "Unexpected saves in $dir" }
        $options = @($last.seed, $last.rule, 9600, $end) + $dates
        Wait-DeliverySlot
        & "$out/ReturnReader.exe" @options > "$dir/Native.csv"
        if ($LASTEXITCODE) { throw "Native replay failed in $dir" }
        (Get-FileHash -LiteralPath "$dir/Native.csv").Hash | Set-Content -LiteralPath "$dir/Native.sha256"
    }
}
