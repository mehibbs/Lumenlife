function Assert-ReleaseAge($Pin, [DateTimeOffset]$Now) {
    foreach ($value in $Pin.PublishedUtc, $Pin.AssetUpdatedUtc) {
        $date = [DateTimeOffset]::MinValue
        if (![DateTimeOffset]::TryParseExact($value, "yyyy-MM-dd'T'HH:mm:ss'Z'",
                [Globalization.CultureInfo]::InvariantCulture, 'AssumeUniversal', [ref]$date)) {
            throw "Invalid LLVM UTC timestamp '$value' in LLVM.psd1"
        }
        if ($Now - $date -lt [TimeSpan]::FromDays(7)) {
            throw "LLVM release and archive must each be at least seven full days old ($value)"
        }
    }
}

function Assert-ToolHash($Path, $Expected) {
    if (!(Test-Path -LiteralPath $Path -PathType Leaf)) {
        throw "Missing $Path. Run ./Scripts/CChecks/Install.ps1 first."
    }
    if ($Expected -isnot [string] -or $Expected -notmatch '^[a-f0-9]{64}$' -or
            (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $Expected) {
        throw "SHA-256 mismatch for $Path. Check the LLVM.psd1 pin and use a fresh verified copy."
    }
}

function Assert-LLVMTools($Directory, $Pin) {
    Assert-ReleaseAge $Pin ([DateTimeOffset]::UtcNow)
    $format = "$Directory/bin/clang-format.exe"
    $tidy = "$Directory/bin/clang-tidy.exe"
    # Check both binaries before starting either one, even for --version.
    Assert-ToolHash $format $Pin.FormatHash
    Assert-ToolHash $tidy $Pin.TidyHash
    foreach ($tool in $format, $tidy) {
        $output = & $tool --version
        if ($LASTEXITCODE -or !($output -cmatch "version $([regex]::Escape($Pin.Version))$")) {
            throw "Expected LLVM $($Pin.Version) from $tool. Got $output"
        }
    }
    if (!(Test-Path -LiteralPath "$Directory/lib/clang/$($Pin.Version.Split('.')[0])/include/xmmintrin.h")) {
        throw 'Missing LLVM resource headers. Install a fresh verified copy.'
    }
}
