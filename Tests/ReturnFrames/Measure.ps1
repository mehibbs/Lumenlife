function Invoke-ReturnReport([string]$Action, [string]$Key, [string]$Value) {
    & node "$PSScriptRoot/Report.cjs" $Action $out $Key $Value
    if ($LASTEXITCODE) { throw "ReturnFrames $Action failed for $Key" }
}

function Get-FrameAmbient {
    # Names only. Keep command lines, file paths and identities out of the log.
    return @(Get-Process | Select-Object -ExpandProperty ProcessName | Sort-Object -Unique)
}

function Get-FrameCompetition([int]$Own = 0) {
    if (Test-DeliveryOverlap $Own) { 'Delivery overlap' }
    $extra = 'rg','7z','UnrealBuildTool*','UnrealEditor*','*Survey*','*Census*','*Study*',
        '*Field*','*Reader*','*Perf*129*','*Timing*','*Lumenlife*','*ShaderCompileWorker*'
    Get-Process -Name $extra -ErrorAction SilentlyContinue |
        Where-Object Id -ne $Own | Select-Object -ExpandProperty ProcessName -Unique
}

function Invoke-ReturnArm($Job, [string]$Key, [string]$Arm) {
    Wait-DeliverySlot
    $busy = @(Get-FrameCompetition)
    if ($busy.Count) { throw "Competing jobs $busy" }
    $package = $seal.packages[$Arm]
    $exe = Get-FrameBinary $package.windows
    if ((Get-FileHash -LiteralPath $exe).Hash -cne $package.shipping) { throw 'Changed Shipping binary' }
    $power = Get-DeliveryPower
    if ($power -cne $seal.machine.power) { throw 'Power changed' }
    $dir = (New-Item -ItemType Directory -Path "$out/Attempts/$Key/$Arm").FullName
    $flags = $commonFlags + ('-UserDir="' + $dir + '"') + $Job.options.Split(' ')
    $before = @(Get-FrameAmbient)
    $start = [DateTime]::UtcNow
    Write-Host "$($start.ToString('o')) $Key-$Arm $($Job.order) $($Job.options)"
    $process = Start-Process -FilePath $exe -WorkingDirectory (Split-Path $exe -Parent) -ArgumentList $flags -WindowStyle Hidden -PassThru
    $polls = 0
    $peak = 0L
    $privateBytes = 0L
    $overlap = @()
    try {
        while (!$process.WaitForExit(1000)) {
            if ([DateTime]::UtcNow -gt $start.AddMinutes(8)) {
                throw "Timeout. Inspect PID $($process.Id) before resuming."
            }
            $process.Refresh()
            if ($process.HasExited) { break }
            $peak = [Math]::Max($peak, $process.PeakWorkingSet64)
            $privateBytes = [Math]::Max($privateBytes, $process.PrivateMemorySize64)
            $polls++
            $busy = @(Get-FrameCompetition $process.Id)
            if ($busy.Count) { $overlap += "$polls $busy" }
        }
        $process.WaitForExit()
        $exitCode = $process.ExitCode
    } finally {
        $process.Dispose()
    }
    $finished = [DateTime]::UtcNow
    $polls++
    $busy = @(Get-FrameCompetition)
    if ($busy.Count) { $overlap += "$polls $busy" }
    $endPower = Get-DeliveryPower
    $files = [ordered]@{}
    foreach ($name in 'Performance.csv','Performance.txt') {
        $file = "$dir/Saved/$name"
        if (Test-Path -LiteralPath $file -PathType Leaf) { $files[$name] = (Get-FileHash -LiteralPath $file).Hash }
    }
    $load = [ordered]@{
        run="$Key-$Arm"
        options=$Job.options
        flags=$flags
        sha256=$package.shipping
        utc=$start.ToString('o')
        finished=$finished.ToString('o')
        exitCode=$exitCode
        files=$files
        power=$power
        endPower=$endPower
        peakWS=$peak
        maxPrivate=$privateBytes
        polls=$polls
        overlap=$overlap.Count
        interference=$overlap
        before=$before
        after=@(Get-FrameAmbient)
    }
    if ($exitCode -or $files.Count -ne 2 -or !$peak -or !$privateBytes -or $endPower -cne $power) {
        $load | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$dir/FailedLoad.json"
        throw "Process, samples, power or capture failed in $dir"
    }
    $load | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$dir/Load.json"
    Invoke-ReturnReport sample $Key $Arm
}

function Invoke-ReturnPair($Job) {
    for ($attempt = $Job.attempt; $attempt -le 3; ++$attempt) {
        Wait-DeliverySlot
        if (@(Get-FrameCompetition).Count) { throw 'Competing job before pair' }
        $key = "$($Job.id)-$attempt"
        $dir = (New-Item -ItemType Directory -Path "$out/Attempts/$key").FullName
        [ordered]@{key=$key; seal=(Get-FileHash -LiteralPath "$out/Seal.json").Hash; utc=[DateTime]::UtcNow.ToString('o')} |
            ConvertTo-Json | Set-Content -LiteralPath "$dir/Start.json"
        try {
            foreach ($arm in $Job.order.ToCharArray()) {
                Invoke-ReturnArm $Job $key $arm
            }
        } catch {
            [ordered]@{reason=$_.Exception.Message; utc=[DateTime]::UtcNow.ToString('o')} |
                ConvertTo-Json | Set-Content -LiteralPath "$dir/Failure.json"
            Invoke-ReturnReport close $key
            throw
        }
        Invoke-ReturnReport close $key
        $result = Get-Content -LiteralPath "$dir/Receipt.json" -Raw | ConvertFrom-Json
        if (!$result.reason) {
            if ($result.companion) { Invoke-ReturnPair $result.companion }
            return
        }
        Write-Warning "$key $($result.reason). Both arms retained."
    }
    throw "Three contaminated attempts at $($Job.id). Resolve the cause before any further measurements."
}

function Invoke-ReturnPass([int]$Pass) {
    $jobs = @(Get-Content -LiteralPath "$out/Queue.json" -Raw | ConvertFrom-Json | ForEach-Object { $_ })
    $chosen = if ($Priority) {
        '112-91638-1','112-91932-1','3-91638-1','3-91932-1'
    } elseif ($Cells) {
        $Cells.Split(',')
    }
    foreach ($job in $jobs) {
        if ($job.pass -ne $Pass -or ($chosen -and $job.cell -notin $chosen)) { continue }
        if ($Round -and $job.round -ne $Round) { continue }
        Invoke-ReturnPair $job
    }
}
