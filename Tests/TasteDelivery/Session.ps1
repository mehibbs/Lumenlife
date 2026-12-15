# The 11.0 export, counter library, build and process monitor operate on
# the selected candidate. Adapt only the probe in the new scratch export.
function New-TasteProbe([string]$Head,[string]$Scratch){
    New-DeliverySource $root $Head $Scratch
    $probe="$Scratch/Source/Lumenlife/LiveProbe.inl"
    Edit-Once $probe 'LumeSustained110' 'LumeSustained112'
    Edit-Once $probe 'LL_RULE_BLUEPRINT' 'LL_RULE_TASTE'
    Edit-Once $probe 'LUMEN_FORMS_110' 'LUMEN_TASTE_112'
    Edit-Once $probe 'uint32 GeneHash=0;' 'uint32 GeneHash=0,FoodHash=0;'
    Edit-Once $probe '!GeneHash||' '!GeneHash||!Simulation.TasteHash(FoodHash)||!FoodHash||'
    Edit-Once $probe 'GeneHash,live100_history(' 'GeneHash,FoodHash,live100_history('
    Edit-Once $probe 'lights,blueprint,history' 'lights,blueprint,taste,history'
    Edit-Once $probe '%s,%u,%u,%d,%d,%d,%u,' '%s,%u,%u,%d,%d,%d,%u,%u,'
    $code=Get-Content -LiteralPath $probe -Raw
    $header=[regex]::Match($code,'Delivery.States=TEXT\("([^"]+)\\n"\)').Groups[1].Value
    $format=[regex]::Match($code,'Delivery.States\+=FString::Printf\(TEXT\("([^"]+)\\n"\)').Groups[1].Value
    if($header.Split(',').Count -ne 24 -or $format.Split(',').Count -ne 24 -or
       !$header.Contains('lights,blueprint,taste,history')){throw 'Live diagnostic column mismatch'}
    Build-DeliveryCounters $root $Scratch
    $seen=@(& "$Scratch/Smoke.exe" 112)
    if($LASTEXITCODE){throw 'Taste counter fixture failed'}
    $plain=@(& "$Scratch/Plain.exe" 709 112 0 40)
    if($LASTEXITCODE -or $seen.Count -ne 10 -or $plain.Count -ne 42 -or
       ($seen -join '|') -cne ($plain[0,1,6,11,16,21,26,31,36,41] -join '|')){
        throw 'Counter, RNG or world mismatch on rule 112'
    }
    Write-Host 'PASS rule 112 counters including discarded render copies, 24 live state columns'
}

function Get-TasteInputs([string]$Out){
    $hashes=[ordered]@{}
    $scripts=Get-ChildItem -LiteralPath $PSScriptRoot -File | Sort-Object Name
    foreach($file in $scripts){$hashes[$file.Name]=(Get-FileHash -LiteralPath $file.FullName).Hash}
    foreach($path in 'NativeExport.ps1','FormsDelivery/Common.cjs','FormsDelivery/Build.ps1','FormsDelivery/Session.ps1',
        'FormsDelivery/Measure.ps1','FormsDelivery/LiveProbe.inl','Performance97/Session.ps1',
        'Performance100/FramesSession.ps1','Performance100/LiveCore.c','Performance100/LiveTrace.h',
        'Performance100/LiveSmoke.c','Performance100/LiveNative.c','Performance100/NativeApi.h',
        'BlueprintPerformance/Blueprint.csv','BlueprintPerformance/Adapter.c'){
        $hashes[$path]=(Get-FileHash -LiteralPath "$root/Tests/$path").Hash
    }
    foreach($file in 'Plan.json','Endpoints.csv','Openings.csv'){
        $hashes[$file]=(Get-FileHash -LiteralPath "$Out/$file").Hash
    }
    return $hashes
}
function Confirm-TasteInputs([string]$Out,$Seal){
    $hashes=Get-TasteInputs $Out
    if($hashes.Count -ne $Seal.inputs.Count){throw 'Changed delivery input set'}
    foreach($key in $hashes.Keys){
        if($hashes[$key] -cne $Seal.inputs[$key]){throw "Changed delivery input $key"}
    }
}
function Confirm-TasteSession([string]$Out,$Seal){
    Confirm-TasteInputs $Out $Seal
    if((Get-DeliveryHead $root) -cne $Seal.head){throw 'Candidate revision changed'}
    $folder="$base/Readers/$($Seal.nativeTag)"
    Confirm-TasteEndpoints $folder
    if((Get-FileHash -LiteralPath "$folder/Endpoints.json").Hash -cne $Seal.native){
        throw 'Native reference changed'
    }
    Test-DeliveryPackage $Seal.windows $Seal.shipping $Seal.cook
}
function New-TasteSession([string]$Out,[string]$Windows,[string]$NativeTag,[string]$Digest){
    $head=Get-DeliveryHead $root
    Test-DeliveryRoute $root
    $stage=Get-Content -LiteralPath "$root/Source/Lumenlife/Landfall.cpp" -Raw
    $clock=Get-Content -LiteralPath "$root/Source/Lumenlife/LumeClock.h" -Raw
    if(!$stage.Contains('LumeTaste') -or !$stage.Contains(' | taste %u') -or !$clock.Contains('TasteHash(')){
        throw 'Missing Taste launch route, Shipping hash or clock getter'
    }
    $folder="$base/Readers/$NativeTag"
    Confirm-TasteEndpoints $folder
    $shipping=(Get-FileHash -LiteralPath (Get-FrameBinary $Windows)).Hash
    if($Digest -and $Digest -ne $shipping){throw 'Wrong Shipping executable'}
    New-Item -ItemType Directory -Path $Out | Out-Null
    Copy-Item -LiteralPath "$folder/Endpoints.csv","$folder/Openings.csv" -Destination $Out
    & node "$PSScriptRoot/Reference.cjs" endpoints $Out
    if($LASTEXITCODE){throw 'Launch reference rejected'}
    & node "$PSScriptRoot/Report.cjs" plan | Set-Content -LiteralPath "$Out/Plan.json" -Encoding utf8
    if($LASTEXITCODE){throw 'Cannot write launch plan'}
    $seal=[ordered]@{head=$head;shipping=$shipping;windows=$Windows;cook=Get-DeliveryCook $Windows;
        nativeTag=$NativeTag;native=(Get-FileHash -LiteralPath "$folder/Endpoints.json").Hash;
        inputs=Get-TasteInputs $Out}
    $seal | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$Out/Seal.json" -Encoding utf8
    Write-Host "Sealed candidate $head Shipping $shipping and reader $NativeTag"
}

function Invoke-TasteSchedule([string]$Kind,[string]$Out,[string]$Exe,[string]$Digest){
    $jobs=(Get-Content -LiteralPath "$Out/Plan.json" -Raw | ConvertFrom-Json).$Kind
    $size=if($Kind -eq 'Frames'){2}else{1}
    $folder=(New-Item -ItemType Directory -Path "$Out/$Kind").FullName
    $hostInfo=Get-DeliveryHost
    $hostInfo | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$folder/Host.json"
    $sequence=0
    for($i=0;$i -lt $jobs.Count;$i+=$size){
        foreach($attempt in 1..3){
            $overlap=0
            for($j=$i;$j -lt $i+$size;$j++){
                $job=$jobs[$j]
                Write-Host "Launching $($job.id)-$attempt of $($jobs.Count) scheduled $Kind trials"
                $sequence++
                $overlap+=Invoke-DeliveryTrial $job $folder $Exe $Digest $sequence $attempt $hostInfo.power
                if($Kind -eq 'Frames'){
                    & node "$PSScriptRoot/Report.cjs" sample $Out $job.id $attempt
                    if($LASTEXITCODE){throw "Invalid frame capture at $($job.id)-$attempt"}
                }else{
                    $states=@(Import-Csv -LiteralPath "$folder/$($job.id)-$attempt/Saved/LiveState.csv")
                    if($states.Count -ne 3 -or $states[-1].event -cne 'finish' -or
                       $states[-1].rule -ne '112' -or $states[-1].seed -ne '91638' -or
                       ![uint32]$states[-1].taste -or ![uint32]$states[-1].blueprint){
                        throw "Wrong live endpoint at $($job.id)-$attempt"
                    }
                }
            }
            if(!$overlap){break}
            if($attempt -eq 3){throw "Three contaminated attempts at $($jobs[$i].id)"}
            Write-Warning "Overlap. Retaining both orders where paired and repeating this unit."
        }
    }
}

function New-TasteReplays([string]$Out,$Seal){
    # Replay after all launches. Identical endpoints can share a trace only
    # when their actual autosave cutoffs are also identical.
    $folder="$base/Readers/$($Seal.nativeTag)"
    $reader="$folder/Bin/NativeReader112.exe"
    $archive=(New-Item -ItemType Directory -Path "$Out/Native").FullName
    $done=@{}
    foreach($trial in Get-ChildItem -LiteralPath "$Out/Live" -Directory){
        $states=@(Import-Csv -LiteralPath "$($trial.FullName)/Saved/LiveState.csv")
        $last=[int]$states[-1].tick
        $saves=@(Get-ChildItem -LiteralPath "$($trial.FullName)/Saved" -File -Recurse -Filter '*.lumen' |
            ForEach-Object {[int](Get-Content -Raw -LiteralPath $_.FullName | ConvertFrom-Json).tick} | Sort-Object)
        $expected=if($trial.Name.StartsWith('L11-')){2}else{0}
        if($last -le 9600 -or $last -gt 116080 -or $saves.Count -ne $expected){throw "Incomplete $($trial.Name)"}
        $options=@('live',"$last")+$saves
        $file="$archive/$($options -join '-').csv"
        if(!$done.ContainsKey($file)){
            Wait-DeliverySlot
            Confirm-TasteEndpoints $folder
            & $reader @options > $file
            if($LASTEXITCODE){throw "Live reference failed at $last"}
            $done[$file]=(Get-FileHash -LiteralPath $file).Hash
        }
        Copy-Item -LiteralPath $file -Destination "$($trial.FullName)/Native.csv"
        Set-Content -LiteralPath "$($trial.FullName)/Native.sha256" -Value $done[$file]
    }
}
