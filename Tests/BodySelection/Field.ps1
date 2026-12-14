[CmdletBinding()]
param([Parameter(Mandatory)][ValidateSet('Pilot','Development','Repeat','Report','Check')][string]$Phase,
      [ValidateRange(1,2)][int]$Workers=2,[switch]$Verify)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$base="$root/Saved/Shore101F"
$exe="$base/Survey.exe"
$folder=if($Phase -eq 'Check'){'Check'}else{'Field'}
$dir=(New-Item -Path "$base/$folder" -ItemType Directory -Force).FullName
Push-Location -LiteralPath $dir
try {
    if($Phase -in 'Pilot','Development','Repeat'){
        $hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $exe).Hash
        if($Phase -eq 'Pilot'){
            Set-Content -LiteralPath Binary.txt -Encoding ascii -Value $hash
            $first=71001;$last=71004
        }else{
            if((Get-Content -LiteralPath Binary.txt) -cne $hash){throw 'Study program changed between blocks'}
            $first=if($Phase -eq 'Development'){71005}else{71025}
            $last=if($Phase -eq 'Development'){71024}else{71048}
            & node "$PSScriptRoot/Collect.cjs" ($first-1)
            if($LASTEXITCODE){throw 'Earlier block did not pass'}
        }
        $done=@($first..$last | ForEach-Object -Parallel {
            $ErrorActionPreference='Stop'
            $seed=$_
            $line=& $using:exe $seed $using:dir
            if($LASTEXITCODE -or $line -ne "PASS seed $seed all arms and exact marker controls"){throw "Failed sea $seed"}
            Write-Host $line
            $seed
        } -ThrottleLimit $Workers)
        if($done.Count -ne $last-$first+1){throw 'Field run incomplete'}
        & node "$PSScriptRoot/Collect.cjs" $last
        if($LASTEXITCODE){throw "Field integrity failed through $last"}
        if($Phase -ne 'Repeat'){return}
    }
    if($Phase -eq 'Report'){
        & node "$PSScriptRoot/Collect.cjs" 71048
        if($LASTEXITCODE){throw 'Incomplete field files'}
    }
    & node "$PSScriptRoot/Study.cjs" $Phase
    if($LASTEXITCODE){throw 'Study summary failed'}
    if($Verify -and $Phase -ne 'Check'){
        foreach($name in 'Field','Births','Divergence','Activity','Effects','Selection','Margins'){
            $archive=Get-Content -LiteralPath "$root/Notes/Data/10.1/Field/$name.csv"
            $current=Get-Content -LiteralPath "$dir/$name.csv"
            if(($archive -join '|') -cne ($current -join '|')){throw "Mismatch in $name.csv"}
        }
        Write-Output 'PASS all seven field tables match the archive'
    }
} finally {
    Pop-Location
}
