[CmdletBinding()]
param(
 [ValidateSet('Compile','Assets','Sound','Light','Prepare','Run','Proof','Bench','Tour','Gallery','Package','Release')][string]$Phase='Prepare',
 [string]$Engine="C:\Program Files\Epic Games\UE_5.8",
 [string]$Tag='local',
 [int]$Width=2560,[int]$Height=1440,
 [string]$EditorHost='',
 [string]$Archive='',
 [switch]$IsolatedStage,
 [string[]]$Extra=@(),
 [switch]$TemporaryCaptures
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$project=Join-Path $root 'Lumenlife.uproject'
if($Phase -eq 'Release'){
    # UAT updates Binaries in the source checkout, even when -Archive points elsewhere.
    if(Test-Path -LiteralPath "$root\.git" -PathType Leaf){
        throw 'Run Release in the primary checkout after merging. Use Package for a development worktree.'
    }
    $description=(Get-Content -Raw -LiteralPath $project | ConvertFrom-Json).Description
    $config=Get-Content -LiteralPath "$root\Config\DefaultGame.ini"
    $title=($config -match '^ProjectDisplayedTitle=') -replace '^.*",\s*"([^"]+)"\)$','$1'
    if(!$description -or $title.Count -ne 1 -or $title[0] -cne $description){
        throw 'Match the project description in Lumenlife.uproject to ProjectDisplayedTitle in DefaultGame.ini.'
    }
}
$editor=Join-Path $Engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$builder=Join-Path $Engine 'Engine\Build\BatchFiles\Build.bat'
if($Tag -notmatch '^[a-zA-Z0-9_-]+$'){throw 'Choose a simple tag'}
if(!(Test-Path -LiteralPath $editor)){throw "Unreal 5.8 editor was not found under $Engine"}
$logs="$root\Saved\Checks\$Tag"
if($TemporaryCaptures -and ($Phase -ne 'Proof' -or (Test-Path -LiteralPath $logs))){
    throw 'Temporary captures require a Proof run with a fresh tag.'
}
$buildStartedUtc=[DateTime]::UtcNow
New-Item -ItemType Directory -Force -Path $logs|Out-Null
$env:DOTNET_CLI_TELEMETRY_OPTOUT='1'
$env:DOTNET_NOLOGO='1'
$kits=Join-Path (Split-Path $root -Parent) 'NetFx\Kit'
if((Test-Path -LiteralPath "$kits\HostWin64\Win64\Windows Kits\NETFXSDK\4.6.2\Include\um\mscoree.h") -and !$env:UE_SDKS_ROOT){$env:UE_SDKS_ROOT=$kits}
$env:DOTNET_CLI_HOME="$root\Intermediate\DotNet"
# Keep compiler locks and shader scratch in this build tree. Windows
# batch scripts with delayed expansion strip exclamation marks in %TEMP%.
$buildTemp="$root\Intermediate\BuildTemp"
New-Item -ItemType Directory -Force -Path $buildTemp|Out-Null
$env:TEMP=$buildTemp
$env:TMP=$buildTemp
[Environment]::SetEnvironmentVariable('UE-LocalDataCachePath',"$root\Intermediate\LocalCache",'Process')
$common=@('-Unattended','-NoP4','-NoSplash','-NoSound','-NoLiveCoding','-NoCrashDialog','-ddc=InstalledNoZenLocalFallback','-NoScreenMessages','-NoLogTimes')
$working=$root
if($EditorHost){
    $working=Split-Path $editor -Parent
    $env:PATH="$working;$env:PATH"
    $editor=(Resolve-Path -LiteralPath $EditorHost).Path
    $common+=@('-BaseFromWorkingDir')
}
function Invoke-LumenEditor([string]$Name,[string[]]$Options) {
    $log="$logs\$Name.log"
    $arguments=@(('"'+$project+'"')) + $Options + $common + @(('-abslog="'+$log+'"')) + $Extra
    $process=Start-Process -FilePath $editor -WorkingDirectory $working -ArgumentList $arguments -PassThru -WindowStyle Hidden
    Write-Output "$Name PID $($process.Id)"
    if(!$process.WaitForExit(1800000)){throw "$Name has run for 30 min. Inspect its log before continuing."}
    if($process.ExitCode -ne 0 -or !(Test-Path $log)){
        if(Test-Path $log){Get-Content -LiteralPath $log -Tail 27}
        throw "$Name exit $($process.ExitCode)"
    }
    $report=Select-String -LiteralPath $log -CaseSensitive -Pattern 'LUMEN_|: Error:|Failed to compile Material|Fatal error:'
    $report|ForEach-Object {$_.Line}
    if($report|Where-Object {$_.Line -cmatch 'Failed to compile Material|Fatal error:|: Error:'}){throw "Errors in $Name. See $log"}
}
Push-Location $root
try{
  if($Phase -in 'Prepare','Compile','Release'){
    & "$PSScriptRoot\BuildCore.ps1"
    & $builder LumenlifeEditor Win64 Development "-Project=$project" "-Log=$logs\UBT.log" -WaitMutex -NoHotReloadFromIDE -NoUBTMakefiles "-UBARootDir=$root\Intermediate\UBA" "-UBAHost=127.0.0.1" -UBADisableRemote -MaxParallelActions=4
    if($LASTEXITCODE -ne 0){throw 'Editor target failed to compile'}
  }
  if($Phase -in 'Prepare','Assets','Light','Sound'){
    $parts=if($Phase -in 'Light','Sound'){$Phase}else{@('Materials','Deep','Orbit','Sound','Optics','Light')}
    foreach($part in $parts){
        Invoke-LumenEditor $part @('-run=pythonscript',('-script="'+$root+'\Content\Python\BuildLume'+$part+'.py"'),'-AllowCommandletRendering')
        if(!(Select-String -Path "$logs\$part.log" -Pattern "LUMEN_$($part.ToUpperInvariant())_OK" -Quiet)){throw "$part script did not finish"}
    }
  }
  if($Phase -eq 'Run'){
    $launch=Join-Path $root 'Saved\StagedBuilds\Windows\Lumenlife.exe'
    if (!(Test-Path (Join-Path (Split-Path $launch -Parent) 'Engine.exe'))) {
        throw 'Run the Package phase first to build the engine and both views.'
    }
    Start-Process -FilePath $launch -WorkingDirectory (Split-Path $launch -Parent)
  }
  if($Phase -in 'Proof','Bench','Tour','Gallery'){
    $arg=if($Phase -eq 'Gallery'){'-LumeCapture'}else{"-Lume$Phase"}
    $captureBegan=[DateTime]::UtcNow
    if($Phase -eq 'Proof' -and $Extra -contains '-LumeWatchView'){
      $userDir=Join-Path $logs ('Camera-'+[guid]::NewGuid().ToString('N').Substring(0,10))
      $Extra+=('-UserDir="'+$userDir+'"')
    }elseif($Phase -eq 'Proof' -and $Extra -contains '-LumeLearnProof'){
      $userDir=Join-Path $logs ('Learn-'+[guid]::NewGuid().ToString('N').Substring(0,10))
      $Extra+=('-UserDir="'+$userDir+'"')
    }
    Invoke-LumenEditor $Phase @('-game','-RenderOffscreen','-windowed',"-ResX=$Width","-ResY=$Height",'-ForceRes','-NoVSync','-NoLoadingScreen',$arg)
    if($Phase -eq 'Gallery'){
      $index=Get-ChildItem -LiteralPath "$root\Saved\Gallery" -File -Recurse -Filter Gallery.csv |
        Where-Object {$_.LastWriteTimeUtc -ge $captureBegan} | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
      if(!$index -or !(Select-String -Path "$logs\Gallery.log" -Pattern 'LUMEN_GALLERY_DONE 9' -Quiet)){
        throw 'Incomplete gallery'
      }
      & "$PSScriptRoot\CheckGallery.ps1" -Gallery $index.DirectoryName -Width $Width -Height $Height
      Get-ChildItem -LiteralPath $index.DirectoryName -File | Copy-Item -Destination $logs -Force
    }elseif($Phase -eq 'Proof' -and $Extra -contains '-LumeLearnProof'){
      if(!(Select-String -Path "$logs\Proof.log" -Pattern 'LUMEN_LEARN_DONE topics=6 frames=22' -Quiet)){
        throw 'Incomplete learning panel proof'
      }
      & "$PSScriptRoot/CheckLearn.ps1" -UserDir $userDir -Since $captureBegan -Width $Width -Height $Height
    }elseif($Phase -eq 'Proof' -and $Extra -contains '-LumeWatchView'){
      $camera=Join-Path $userDir 'Saved/WatchView'
      $verified=Get-Item -LiteralPath "$camera/Verified.txt"
      $capture=Get-Item -LiteralPath "$camera/FreeRoam.png"
      $report=(Get-Content -LiteralPath $verified.FullName -Raw).Trim()
      if($verified.LastWriteTimeUtc -lt $captureBegan -or $capture.LastWriteTimeUtc -lt $captureBegan -or
          $report -notmatch '^LUMEN_WATCH_VIEW_DONE seed=709 cursor=\d+\.\d{5} world=\d+ tide=\d+$' -or
          !(Select-String -LiteralPath "$logs/Proof.log" -SimpleMatch -Pattern $report -Quiet)){
          throw 'Missing or stale camera proof'
      }
      Add-Type -AssemblyName System.Drawing
      $image=[System.Drawing.Bitmap]::new($capture.FullName)
      try {
          if($image.Width -ne $Width -or $image.Height -ne $Height){throw 'Unexpected camera screenshot size'}
      } finally {
          $image.Dispose()
      }
      if(Get-ChildItem -LiteralPath $userDir -Recurse -File -Filter '*.lumen'){throw 'Camera proof wrote a world'}
      Write-Output "PASS $report at $Width x $Height"
    }elseif($Phase -eq 'Proof' -and $Extra -contains '-LumeExplorer'){
      $folder=Join-Path $root 'Saved/Explorer'
      & "$PSScriptRoot/CheckExplorer.ps1" -Folder $folder -Since $captureBegan -Width $Width -Height $Height
      Get-ChildItem -LiteralPath $folder -File | Where-Object {$_.LastWriteTimeUtc -ge $captureBegan} | Copy-Item -Destination $logs -Force
    }elseif($Phase -eq 'Proof' -and $Extra -contains '-LumeWild'){
      $frames=@(Get-ChildItem -LiteralPath "$root\Saved\Wild" -Filter '*.png' -File|Where-Object {$_.LastWriteTimeUtc -ge $captureBegan})
      if($frames.Count -lt 23 -or !(Select-String -Path "$logs\Proof.log" -Pattern 'LUMEN_WILD_DONE' -Quiet)){throw 'Missing wild observations'}
      $frames|Copy-Item -Destination $logs -Force
    }elseif($Phase -eq 'Proof' -and $Extra -contains '-LumeLesson'){
      $frames=@(Get-ChildItem -LiteralPath "$root\Saved\Lessons" -Filter '*.png' -File|Where-Object {$_.LastWriteTimeUtc -ge $captureBegan})
      if($frames.Count -lt 10 -or !(Select-String -Path "$logs\Proof.log" -Pattern 'LUMEN_LESSON_DONE' -Quiet)){throw 'Missing lesson comparisons'}
      $frames|Copy-Item -Destination $logs -Force
    }elseif($Phase -eq 'Proof' -and $Extra -contains '-LumeCiv'){
      $frames=@(Get-ChildItem -LiteralPath "$root\Saved\Rise" -Filter '*.png' -File|Where-Object {$_.LastWriteTimeUtc -ge $captureBegan})
      if($frames.Count -lt 14 -or !(Select-String -Path "$logs\Proof.log" -Pattern 'LUMEN_WEAVE_DONE' -Quiet)){throw 'Missing Civilisation observations'}
      $frames|Copy-Item -Destination $logs -Force
    }elseif($Phase -eq 'Proof' -and $Extra -contains '-LumeWatch'){
      $watch=@(Get-ChildItem -LiteralPath "$root\Saved\Watch" -Filter '*.png' -File |Where-Object {$_.LastWriteTimeUtc -ge $captureBegan})
      if($watch.Count -lt 31 -or !(Select-String -Path "$logs\Proof.log" -Pattern 'LUMEN_WATCH_DONE' -Quiet)){throw 'Failed unattended observation'}
      $photo=Get-ChildItem -LiteralPath "$root\Saved\Gallery\Photos" -File -Filter 'LivingLight*.png' |
        Where-Object {$_.LastWriteTimeUtc -ge $captureBegan} | Select-Object -First 1
      if(!$photo){throw 'The clean photograph was not captured'}
      Copy-Item -LiteralPath $photo.FullName -Destination $logs -Force
      $watch|Copy-Item -Destination $logs -Force
    }elseif($Phase -eq 'Proof' -and $Extra -contains '-LumeBegin'){
      $cohort=@(Get-ChildItem -LiteralPath "$root\Saved\Genesis" -Filter '*.png' -File|Where-Object {$_.LastWriteTimeUtc -ge $captureBegan})
      if($cohort.Count -lt 32 -or !(Select-String -Path "$logs\Proof.log" -Pattern 'LUMEN_FIRST_COMPLETE' -Quiet)){throw 'Missing First Tide observations'}
      $cohort|Copy-Item -Destination $logs -Force
    }elseif($Phase -eq 'Proof'){
      $frames=@(Get-ChildItem -LiteralPath "$root\Saved\Study" -Filter '*.png' -File|Where-Object {$_.LastWriteTimeUtc -ge $captureBegan})
      if($frames.Count -lt 11 -or !(Select-String -Path "$logs\Proof.log" -Pattern 'LUMEN_RESUME_OK' -Quiet) -or !(Select-String -Path "$logs\Proof.log" -Pattern 'LUMEN_PROOF_COMPLETE' -Quiet)){throw 'Missing study frames'}
      $frames|Copy-Item -Destination $logs -Force
    }
    if($Phase -eq 'Bench'){
      Copy-Item -LiteralPath "$root\Saved\Performance.csv","$root\Saved\Performance.txt" -Destination $logs -Force
    }
  }
  if($Phase -in 'Package','Release'){
    if(!$Archive){$Archive="$root\Saved\Package"}
    # Keep a running desktop and its engine intact during a separate playtest build.
    $stageRoot=if($IsolatedStage){"$logs\Stage"}else{"$root\Saved\StagedBuilds"}
    $env:uebp_LogFolder="$logs\UAT"
    $env:uebp_FinalLogFolder="$logs\UAT"
    $env:uebp_EngineSavedFolder="$logs\Artifacts"
    & "$Engine\Engine\Build\BatchFiles\RunUAT.bat" -WaitForUATMutex BuildCookRun "-project=$project" -noP4 -unattended -platform=Win64 -clientconfig=Shipping -build -cook -map=/Engine/Maps/Entry -nodebuginfo -stage "-stagingdirectory=$stageRoot" -pak -iostore -archive "-archivedirectory=$Archive" -skipbuildeditor -utf8output -nocompileuat -nocompile "-ubtargs=-WaitMutex -UBARootDir=$root\Intermediate\UBA -UBAHost=127.0.0.1 -UBADisableRemote -NoUBTMakefiles -MaxParallelActions=4" -ddc=InstalledNoZenLocalFallback -additionalcookeroptions=-NoSound
    if($LASTEXITCODE){throw 'Unreal packaging failed'}
    # Slate's widget metadata can retain the machine's checkout path.
    $binary=Join-Path $Archive 'Windows\Lumenlife\Binaries\Win64\Lumenlife-Win64-Shipping.exe'
    # Latin1 preserves the bytes, including unaligned UTF-16 strings.
    $latin1=[Text.Encoding]::GetEncoding(28591)
    $bytes=[IO.File]::ReadAllText((Resolve-Path -LiteralPath $binary).Path,$latin1)
    foreach($path in @($root,$env:USERPROFILE)){
        if(!$path){continue}
        foreach($location in $path,$path.Replace('\','/')){
            foreach($encoding in [Text.Encoding]::UTF8,[Text.Encoding]::Unicode){
                $needle=$latin1.GetString($encoding.GetBytes($location))
                if($bytes.IndexOf($needle,[StringComparison]::OrdinalIgnoreCase) -ge 0){
                    throw 'The Shipping binary contains a local source path'
                }
            }
        }
    }
    $relative='Binaries\Win64\Lumenlife-Win64-Shipping.exe'
    $stage=Join-Path $stageRoot 'Windows'
    $rootHash=(Get-FileHash -LiteralPath "$root\$relative" -Algorithm SHA256).Hash
    foreach($file in $binary,"$stage\Lumenlife\$relative"){
        if((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $rootHash){
            throw "Shipping executable differs from the project build at $file"
        }
    }
    Write-Output "Root, staged and archived Shipping executables match SHA-256 $rootHash"
    # Old study shortcuts launch Unreal directly without an engine session.
    Copy-Item -LiteralPath "$root\Simulate\README.md" -Destination (Join-Path $Archive 'Windows\Getting started.md') -Force
    # Keep Unreal in its own directory. The entry point in both Windows
    # folders opens the desktop menu and connects to the independent engine.
    $windows = Join-Path $Archive 'Windows'
    & "$root\Simulate\Build.ps1" -Destination $windows
    foreach($name in 'Lumenlife.exe','Engine.exe','SeaDiscovery.dll'){
        $source = Join-Path $windows $name
        Copy-Item -LiteralPath $source -Destination $stage -Force
        if((Get-FileHash -LiteralPath $source).Hash -ne (Get-FileHash -LiteralPath (Join-Path $stage $name)).Hash){
            throw "Desktop component differs from archive: $name"
        }
    }
    if($Phase -eq 'Release'){
        & "$PSScriptRoot\VerifyDawn.ps1" -Windows $stage -Tag $Tag -Width $Width -Height $Height
    }
  }
}finally{Pop-Location}

# Reaching here means all checks for the requested phase passed.
if ($Phase -in 'Compile','Prepare','Package','Release','Proof') {
    . "$PSScriptRoot/BuildStorage.ps1"
    try {
        if ($Phase -in 'Package','Release') { Show-LumenBuildSpace $root }
        if ($TemporaryCaptures) { Register-LumenTemporaryCaptures $root $Tag $captureBegan }
        if ($Phase -ne 'Proof') { Clear-LumenCompilerOutput $root $buildStartedUtc }
        Clear-LumenTemporaryCaptures $root
    } catch {
        Write-Warning "Build succeeded. Storage cleanup incomplete. $_"
    }
}
