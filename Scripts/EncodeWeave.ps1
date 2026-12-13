param([string]$Encoder='ffmpeg',[string]$Destination='',[string]$Reel='')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(!$Destination){$Destination="$root\Saved\Civilisation.mp4"}
if(!$Reel){$Reel="$root\Saved\CivReel"}
$frames=@(Get-ChildItem -LiteralPath $Reel -Filter frame-*.png)
if($frames.Count -ne 720){throw "Expected 720 native frames, got $($frames.Count)"}
# The two source masters are the assets in the game. In this standalone
# clip only, let the water tail fade to silence over the final 650 ms.
$mix="[2:a]volume='0.25+0.75*clip((t-22)/2,0,1)':eval=frame,afade=t=out:st=23.35:d=0.65[bed];[1:a][bed]amix=inputs=2:normalize=0[sound]"
& $Encoder -hide_banner -loglevel error -nostdin -y -framerate 30 -start_number 0 -i "$Reel\frame-%04d.png" -i "$root\Bridge\Audio\S_Weave.wav" -i "$root\Bridge\Audio\S_Water.wav" -filter_complex $mix -map 0:v:0 -map '[sound]' -t 24 -c:v libx264 -crf 16 -preset fast -vf 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p' -color_primaries bt709 -color_trc bt709 -colorspace bt709 -c:a aac -b:a 224k -movflags +faststart $Destination
if($LASTEXITCODE -ne 0){throw 'Could not encode Civilisation'}
& $Encoder -hide_banner -loglevel error -xerror -nostdin -i $Destination -map 0 -f null -
if($LASTEXITCODE -ne 0){throw 'Preview failed decode check'}
Get-Item -LiteralPath $Destination|Select-Object FullName,Length
