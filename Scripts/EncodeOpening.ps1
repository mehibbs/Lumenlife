param([string]$Encoder='ffmpeg',[string]$Destination='',[string]$Reel='',[switch]$Wild,[switch]$Stream)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(!$Destination){$Destination=if($Wild){"$root\Saved\FirstLight.mp4"}else{"$root\Saved\TheFirstTide.mp4"}}
if(!$Reel){$Reel="$root\Saved\Overture"}
$frames=@(Get-ChildItem -LiteralPath $Reel -Filter frame-*.png)
if($frames.Count -ne 1230){throw "Expected 1230 game frames, found $($frames.Count)"}
# The wild preview ends at the handoff, before the live mixer takes over.
# The classic reel includes two more seconds of the continuous performance.
$duration=if($Wild){39}else{41}
$fade=if($Wild){'st=38.65:d=0.35'}else{'st=39.8:d=1.2'}
$mix='[2:a]asplit=2[wash][depth];[wash]volume=0.64,afade=t=in:st=0:d=2:curve=hsin,afade=t=out:st=14:d=2:curve=hsin[orbit];'+
    '[depth]volume=0.78,afade=t=in:st=22.9:d=2.8:curve=hsin[sea];[1:a]adelay=15000:all=1[film];'+
    '[film][orbit][sea]amix=inputs=3:normalize=0,afade=t=out:'+$fade+'[score]'
$inputArgs=@('-hide_banner','-loglevel','error','-nostdin','-y','-framerate','30','-start_number','0',
    '-i',"$Reel\frame-%04d.png",'-i',"$root\Bridge\Audio\S_FirstTide.wav",'-stream_loop','-1','-i',"$root\Bridge\Audio\S_Sea.wav",
    '-filter_complex',$mix,'-map','0:v:0','-map','[score]','-t',$duration,'-c:v','libx264','-crf','15','-preset','fast',
    '-vf','scale=out_color_matrix=bt709:out_range=tv,format=yuv420p','-colorspace','bt709','-color_primaries','bt709',
    '-color_trc','bt709','-c:a','aac','-b:a','256k')
if($Stream){
    # A non-seekable output needs a fragmented MP4. PowerShell 7.4 or
    # later preserves native stdout as bytes when writing it to a file.
    if($PSVersionTable.PSVersion -lt [Version]'7.4'){throw 'Stream requires PowerShell 7.4 or later'}
    & $Encoder @inputArgs -movflags +frag_keyframe+delay_moov+default_base_moof -f mp4 pipe:1 > $Destination
}else{
    & $Encoder @inputArgs -movflags +faststart $Destination
}
if($LASTEXITCODE){throw 'First Tide preview encode failed'}
& $Encoder -hide_banner -loglevel error -nostdin -i $Destination -map 0 -f null -
if($LASTEXITCODE){throw 'First Tide preview decode failed'}
Get-Item -LiteralPath $Destination|Select-Object FullName,Length
