# Check both the action trace and the actual UI rendered in each offscreen frame.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Folder,
    [Parameter(Mandatory)][datetime]$Since,
    [int]$Width=1920,
    [int]$Height=1080
)
$ErrorActionPreference='Stop'
$expected='LUMEN_EXPLORER_DONE seed=709 world=3312381551 tide=3506400662 lives=121 frames=23'
$record=Get-Item -LiteralPath (Join-Path $Folder 'Verified.txt')
if($record.LastWriteTimeUtc -lt $Since -or (Get-Content -Raw -LiteralPath $record.FullName).Trim() -ne $expected){
    throw 'Explorer did not finish this run with both expected hashes'
}
Add-Type -AssemblyName System.Drawing
$views='tree','search','ranges','matches','population','bin','changes','dead','record','large','double','extinction','reseed','tara','classic','confirm'
$views+='directory','card','chart','traits','founders','totals','help'
$digests=@{}
for($i=0;$i -lt $views.Count;$i++){
    $leaf='{0:d2}-{1}.png' -f ($i+1),$views[$i]
    $file=Get-Item -LiteralPath (Join-Path $Folder $leaf)
    if($file.LastWriteTimeUtc -lt $Since){throw "Stale $leaf"}
    $hash=(Get-FileHash -Algorithm SHA256 -LiteralPath $file.FullName).Hash
    if($digests.ContainsKey($hash)){throw "Identical explorer frames $leaf and $($digests[$hash])"}
    $digests[$hash]=$leaf
    $picture=[System.Drawing.Bitmap]::new($file.FullName)
    try {
        if($picture.Width -ne $Width -or $picture.Height -ne $Height){throw "Incorrect size for $leaf"}
        if($views[$i] -eq 'confirm'){continue}
        # Sample the dark teal navigation strip as well as the bright labels.
        # A viewport-only capture of the same running scene must fail here.
        $scale=[Math]::Min(($Width-12)/1440.0,($Height-12)/810.0)
        $dark=0
        $light=0
        for($y=12;$y -lt 55;$y+=2){
            for($x=10;$x -lt 1420;$x+=3){
                $c=$picture.GetPixel([int]($Width/2+($x-720)*$scale),[int]($Height/2+($y-405)*$scale))
                if($c.R -lt 70 -and $c.G -gt $c.R+8 -and $c.B -gt $c.G -and $c.B -lt 125){$dark++}
                if($c.G -gt 180 -and $c.B -gt 145){$light++}
            }
        }
        if($dark -lt 5000 -or $light -lt 45){throw "Missing Slate header on $leaf ($dark, $light)"}
    } finally {$picture.Dispose()}
}
Write-Output "PASS $expected at $Width x $Height"
