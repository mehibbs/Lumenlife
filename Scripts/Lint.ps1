[CmdletBinding()]
param([string]$Python = 'python')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    $files = git ls-files -- '*.ps1' '*.cjs' '*.py' '*.json' '*.uproject'
    if ($LASTEXITCODE -or !$files) { throw 'Cannot list tracked scripts' }
    foreach ($file in $files) {
        switch ([IO.Path]::GetExtension($file)) {
            '.ps1' {
                $errors = $null
                $null = [Management.Automation.Language.Parser]::ParseFile(
                    (Resolve-Path -LiteralPath $file).Path, [ref]$null, [ref]$errors)
                if ($errors) { throw "$file`n$($errors -join [Environment]::NewLine)" }
            }
            '.cjs' {
                node --check $file
                if ($LASTEXITCODE) { throw "Invalid JavaScript in $file" }
            }
            '.py' {
                & $Python -m py_compile $file
                if ($LASTEXITCODE) { throw "Invalid Python in $file" }
            }
            default {
                Get-Content -LiteralPath $file -Raw | ConvertFrom-Json -AsHashtable | Out-Null
            }
        }
    }
    Write-Output "Checked syntax of $($files.Count) tracked files"
} finally {
    Pop-Location
}
