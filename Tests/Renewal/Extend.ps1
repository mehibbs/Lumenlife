# Use the very same executable and verify the pilot tables before any extension.
[CmdletBinding()]
param(
    [ValidatePattern('^[A-Za-z0-9_-]+$')][string]$Tag='Renewal105J',
    [switch]$Check
)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$out=(Resolve-Path -LiteralPath "$root/Saved/$Tag").Path
$archive="$root/Notes/Data/10.5/Renewal"
function Confirm-RenewalTable([string]$name){
    $actual=Get-Content -LiteralPath "$out/$name.csv"
    $known=Get-Content -LiteralPath "$archive/$name.csv"
    if(($actual -join "`n") -cne ($known -join "`n")){throw "Changed $name records"}
    Write-Output "Matched $($actual.Count-1) $name rows"
}
Confirm-RenewalTable Pilot
Confirm-RenewalTable Turns
foreach($block in 'development','repeat'){
    $jobs=foreach($part in 1,2){
        $name="$block$part"
        $dir=(New-Item -ItemType Directory -Path "$out/$name" -Force).FullName
        Start-Process -FilePath "$out/Pilot.exe" -ArgumentList $name -WorkingDirectory $dir -PassThru -WindowStyle Hidden `
            -RedirectStandardOutput "$dir/Report.log" -RedirectStandardError "$dir/Error.log"
    }
    foreach($job in $jobs){$job.WaitForExit()}
    foreach($part in 1,2){
        Get-Content -LiteralPath "$out/$block$part/Report.log"
        if($jobs[$part-1].ExitCode){throw "Failed $block$part. See Error.log in that directory."}
    }
}
# Only new rows here. 709 and 71001 through 71004 stay in the pilot.
foreach($file in 'Pilot','Turns'){
    $name=if($file -eq 'Pilot'){'Census'}else{'AdditionalTurns'}
    $lines=foreach($dir in 'development1','development2','repeat1','repeat2'){
        $rows=Get-Content -LiteralPath "$out/$dir/$file.csv"
        if($dir -eq 'development1'){$rows[0]}elseif($rows[0] -cne $header){throw 'Changed column names'}
        $header=$rows[0]
        $rows | Select-Object -Skip 1
    }
    Set-Content -LiteralPath "$out/$name.csv" -Encoding ascii -NoNewline -Value (($lines -join "`n")+"`n")
    if($Check){Confirm-RenewalTable $name}
}
