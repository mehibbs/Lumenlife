param([string]$Encoder='ffmpeg',[string]$Destination='',[string]$Reel='')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(!$Destination){$Destination="$root\Saved\Landfall-UE.mp4"}
if(!$Reel){$Reel="$root\Saved\Reel"}
$frames=@(Get-ChildItem -LiteralPath $Reel -Filter frame-*.png)
if($frames.Count -ne 648){throw "Expected 648 native screenshots, got $($frames.Count)"}
# The title and iris, camera, geometry and lighting come from the game itself.
# Match the score, sea and rain buses at their cinematic levels. The touchdown
# is baked into the same master that plays when the film starts in game.
& $Encoder -hide_banner -loglevel error -nostdin -y -framerate 30 -start_number 0 -i "$Reel\frame-%04d.png" -i "$root\Bridge\Audio\S_Crossing.wav" -i "$root\Bridge\Audio\S_Water.wav" -i "$root\Bridge\Audio\S_Rain.wav" -filter_complex '[2:a]volume=0.25[bed];[1:a][bed][3:a]amix=inputs=3:normalize=0,afade=t=out:st=20.45:d=1.15[sound]' -map 0:v:0 -map '[sound]' -t 21.6 -c:v libx264 -crf 16 -preset fast -vf 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p' -color_primaries bt709 -color_trc bt709 -colorspace bt709 -c:a aac -b:a 224k -movflags +faststart $Destination
if($LASTEXITCODE -ne 0){throw 'Native preview encode failed'}
& $Encoder -hide_banner -loglevel error -nostdin -i $Destination -map 0 -f null -
if($LASTEXITCODE -ne 0){throw 'Preview failed decode check'}
Get-Item -LiteralPath $Destination|Select-Object FullName,Length
