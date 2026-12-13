param([string]$Encoder='ffmpeg',[string]$Destination='',[string]$Reel='')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(!$Destination){$Destination="$root\Saved\TheFirstTide.mp4"}
if(!$Reel){$Reel="$root\Saved\Overture"}
$frames=@(Get-ChildItem -LiteralPath $Reel -Filter frame-*.png)
if($frames.Count -ne 780){throw "Expected 780 game frames, found $($frames.Count)"}
# Use the same performance and underwater bed as the game. Fade only at
# the end of the preview. The real playhead continues into the ocean.
& $Encoder -hide_banner -loglevel error -nostdin -y -framerate 30 -start_number 0 -i "$Reel\frame-%04d.png" -i "$root\Bridge\Audio\S_FirstTide.wav" -stream_loop -1 -i "$root\Bridge\Audio\S_Sea.wav" -filter_complex '[2:a]volume=0.78,afade=t=in:st=7.9:d=2.8:curve=hsin[sea];[1:a][sea]amix=inputs=2:normalize=0,afade=t=out:st=24.8:d=1.2[score]' -map 0:v:0 -map '[score]' -t 26 -c:v libx264 -crf 15 -preset fast -vf 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p' -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:a aac -b:a 256k -movflags +faststart $Destination
if($LASTEXITCODE){throw 'First Tide preview encode failed'}
& $Encoder -hide_banner -loglevel error -nostdin -i $Destination -map 0 -f null -
if($LASTEXITCODE){throw 'First Tide preview decode failed'}
Get-Item -LiteralPath $Destination|Select-Object FullName,Length
