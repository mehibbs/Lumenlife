# Check the figures themselves. A changing caption alone cannot pass.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$UserDir,
    [Parameter(Mandatory)][datetime]$Since,
    [Parameter(Mandatory)][int]$Width,
    [Parameter(Mandatory)][int]$Height
)
$ErrorActionPreference='Stop'
$folder=Join-Path $UserDir 'Saved/Learn'
if(Get-ChildItem -LiteralPath $UserDir -Filter '*.lumen' -File -Recurse){throw 'Learning proof wrote a world save'}
$topics='Network','Memory','Reward','Credit','Imitation','Evidence'
$history='Light17','Light257','Light497'
$names='Decision','Live','Inspect','Help','Atlas','Study','Replay','Zora','Example','Cinema'
foreach($topic in $topics+$history){$names+=$topic,"$topic-try"}
Add-Type -AssemblyName System.Drawing
foreach($name in $names){
    $file=Get-Item -LiteralPath "$folder/$name.png"
    if($file.LastWriteTimeUtc -lt $Since){throw "Stale capture $name"}
    $image=[System.Drawing.Bitmap]::new($file.FullName)
    try{
        if($image.Width -ne $Width -or $image.Height -ne $Height){throw "Wrong image size for $name"}
    }finally{$image.Dispose()}
}

$k=[Math]::Min($Width/1440.0,$Height/810.0)
foreach($topic in $topics+$history){
    $before=[System.Drawing.Bitmap]::new("$folder/$topic.png")
    $after=[System.Drawing.Bitmap]::new("$folder/$topic-try.png")
    try{
        $lit=0
        $changed=0
        $pathChanged=0
        for($y=-138;$y -lt 162;$y+=3){
            for($x=-500;$x -lt 500;$x+=3){
                $u=[int]($Width/2+$x*$k)
                $v=[int]($Height/2+$y*$k)
                $a=$before.GetPixel($u,$v)
                $b=$after.GetPixel($u,$v)
                if(($a.R+$a.G+$a.B) -gt 390){$lit++}
                if(([Math]::Abs($a.R-$b.R)+[Math]::Abs($a.G-$b.G)+[Math]::Abs($a.B-$b.B)) -gt 110){
                    $changed++
                    if($x -lt 115 -and $y -ge -80 -and $y -lt 103){$pathChanged++}
                }
            }
        }
        if($lit -lt 140 -or $changed -lt 45){throw "Missing or static diagram for $topic ($lit lit, $changed changed)"}
        if($topic -in $history -and $pathChanged -lt 12){throw "No comparison path for $topic ($pathChanged)"}
        "$topic   $lit bright samples, $changed changed"
    }finally{$before.Dispose();$after.Dispose()}
}
"PASS six interactive diagrams, three archived light decisions and $($names.Count) captures in $folder"
