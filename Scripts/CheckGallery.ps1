# Check the same nine in-engine stills in a development or packaged capture.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Gallery,
    [int]$Width=3840,
    [int]$Height=2160,
    [string]$Reference
)
$ErrorActionPreference='Stop'
$shots=@('Bell','Reef','Uplands','Birth','Pursuit','Contact','Rain','Arch','Shore')
$rows=@(Import-Csv -LiteralPath (Join-Path $Gallery 'Gallery.csv'))
if($rows.Count -ne $shots.Count -or @(Get-ChildItem -LiteralPath $Gallery -Filter '*.png' -File).Count -ne $shots.Count){
    throw 'Expected nine records and nine stills'
}
if($Reference){
    $previous=@(Import-Csv -LiteralPath (Join-Path $Reference 'Gallery.csv'))
    if($previous.Count -ne $rows.Count){throw 'Incomplete reference gallery'}
}
for($i=0;$i -lt $shots.Count;$i++){
    $name=$shots[$i]
    $row=$rows[$i]
    $seed=if($i -lt 5){709}else{306}
    if($row.frame -ne $name -or [int]$row.seed -ne $seed -or [int]$row.focus -le 0 -or
       [int]$row.width -ne $Width -or [int]$row.height -ne $Height -or [int]$row.scale -ne 100){
        throw "Unexpected scene or render settings for $name"
    }
    $path=Join-Path $Gallery ('{0:d2}-{1}.png' -f $i,$name)
    $stream=[System.IO.File]::OpenRead($path)
    try {
        $header=[byte[]]::new(24)
        if($stream.Read($header,0,24) -ne 24 -or $stream.Length -lt 8192 -or
            [System.BitConverter]::ToString($header,0,8) -ne '89-50-4E-47-0D-0A-1A-0A'){
            throw "Invalid PNG for $name"
        }
        $w=[System.Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,16))
        $h=[System.Net.IPAddress]::NetworkToHostOrder([BitConverter]::ToInt32($header,20))
        if($w -ne $Width -or $h -ne $Height){throw "Wrong output dimensions for $name"}
    } finally {$stream.Dispose()}
    if($Reference){
        foreach($key in 'frame','seed','tick','cursor','focus','world','tide','x','y','z','pitch','yaw','fov'){
            if([string]::IsNullOrWhiteSpace($row.$key) -or $row.$key -ne $previous[$i].$key){
                throw "$name diverged at $key"
            }
        }
    }
}
if($rows[2].tick -ne '9600' -or $rows[2].world -ne '3312381551' -or $rows[2].tide -ne '3506400662'){
    throw 'Sea 709 did not return to the verified state'
}
"PASS nine native ${Width}x${Height} frames in $Gallery"
