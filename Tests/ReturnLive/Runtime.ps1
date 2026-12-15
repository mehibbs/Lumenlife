# A commit supplies all game sources. The harness checkout supplies only the
# independent reader and unchanged utilities. Never export a working tree.
$baseline = '4421df7ddc94018860e739acc1858b9cae1a80c1'
$fastView = '76d781be0d5aa4fac5026df4ff599759fbaae60c'
$crowdView = 'd3adce706a2422ede54a078ce33731ad396197d8'
$baselineHash = '847ECF550774282173B389110F96D41D61160C36AC41F4A6C0B66807A0A60B12'
$priorHash = '67C15CF45F41C7A6324D99AA07D48BC9308358B8EEB5AA05E88E59825BDDD973'
$fastViewHash = '6875FD326600D6329548B5BC1881DF796328239F12235B55B9AF500E8F9ECD08'
$crowdViewHash = '7D451304E1DF6E50253C89DB98DB8B70D98D51B7F190D0596C4912CDA92C5977'

function Get-ReturnRuntime([string]$Revision) {
    if (!$Revision) { $Revision = $baseline }
    if ($Revision -notmatch '^[0-9a-f]{7,40}$') { throw 'Supply a Git commit ID' }
    $commit = git -C $root --no-replace-objects rev-parse --verify "$Revision^{commit}"
    if ($LASTEXITCODE -or $commit -cnotin $baseline,$fastView,$crowdView) {
        throw 'Unreviewed live runtime'
    }
    if ($commit -ceq $baseline) {
        return [ordered]@{release=$commit; version=128; receipt='LUMEN_RETURN_128'; blobs=[ordered]@{}}
    }
    # Nine replacements in the first reviewed repair, ten in the second.
    # Both the permitted path and its exact target blob must agree.
    $blobs = [ordered]@{
        'Config/DefaultGame.ini' = 'f0240c5c142f0025d7aa771ed0054ee0bd104643'
        'Lumenlife.uproject' = '7aa6af697ba05c5cee2cc473bc94eb37007e80da'
        'Source/Lumenlife/GuideHost.cpp' = 'fa7f5d45c93f2667b756887fdbf17db756119237'
        'Source/Lumenlife/Landfall.cpp' = '8ee93b3336c151c72fa8a431ad27fdc2343ba2ce'
        'Source/Lumenlife/LumeClock.cpp' = '40a101f4e33a82bb5038988d41c449ef22ed4f60'
        'Source/Lumenlife/LumeHabitat.cpp' = 'b0f0c760256b2c8ed2536b9f0d07410cc3ec2dfa'
        'Source/Lumenlife/LumeHabitat.h' = '33f25d0e64f2a93f00f0429aa3808e2352155ab9'
        'Source/Lumenlife/LumeShoal.cpp' = 'b2a1395b754827884b5e37948d17469586159ccd'
        'Source/Lumenlife/SiblingProof.inl' = '3f5883dda6f7f2982305d0a9b96bf7e1da220986'
    }
    if ($commit -ceq $crowdView) {
        $blobs['Source/Lumenlife/Landfall.cpp'] = '4c88865219e155878e3283216ed871b4a9fcaa1a'
        $blobs['Source/Lumenlife/LumeShoal.cpp'] = '688b71e590cc745f00f6b7b12e6a2c1866fbb73e'
        $blobs['Source/Lumenlife/LumeShoal.h'] = '9756a2272ddec326c07d88bc40e75db035414059'
    }
    return [ordered]@{release=$commit; version=129; receipt="LUMEN_RETURN_129_$commit"; blobs=$blobs}
}

function Test-ReturnDelta($Runtime) {
    $paths = 'Bridge','Config','Content','Source','Plugins','Build','Lumenlife.uproject','Play Lumenlife.cmd'
    $changes = @(git -C $root --no-replace-objects diff --raw --no-abbrev --no-renames $baseline $Runtime.release -- @paths)
    if ($LASTEXITCODE -or $changes.Count -ne $Runtime.blobs.Count) { throw 'Unexpected production change set' }
    foreach ($change in $changes) {
        if ($change -cnotmatch '^:100644 100644 [a-f0-9]{40} ([a-f0-9]{40}) M\t(.+)$') {
            throw "Unexpected production change $change"
        }
        $file = $Matches[2]
        if ($file -cnotin $Runtime.blobs.Keys -or $Matches[1] -cne $Runtime.blobs[$file]) {
            throw "Unreviewed production blob $file"
        }
    }
}

function Test-ReturnArchive([string]$Revision, [string]$Digest) {
    if ($Digest -cnotmatch '^[0-9A-F]{64}$') { throw 'Supply the reviewed inner Shipping SHA-256' }
    if ($Revision -ceq $baseline -and $Digest -ceq $baselineHash) { return }
    if ($Revision -ceq $fastView -and $Digest -ceq $fastViewHash) { return }
    if ($Revision -ceq $crowdView -and $Digest -ceq $crowdViewHash) { return }
    throw 'Wrong archive for this revision'
}

function Test-ReturnCode {
    if ((git -C $root --no-replace-objects rev-parse v12.8) -cne 'af66b14f9bf566676b37ea640ee90b87834046da' -or
        (git -C $root --no-replace-objects rev-parse 'v12.8^{}') -cne $baseline) { throw '12.8 tag changed' }
    Test-ReturnDelta $runtime
    # The helper functions, standalone header, native reader sources and
    # launch references used here must be the ones reviewed on 12.8.
    $controls = 'Bridge','Source/ThirdParty/Lumen','Tests/ShoreReplay/Standalone.h',
        'Tests/BlueprintPerformance/Blueprint.csv','Tests/TasteDelivery/Reference.cjs',
        'Tests/FormsDelivery/Common.cjs','Tests/FormsDelivery/Session.ps1',
        'Tests/FormsDelivery/Build.ps1','Tests/FormsDelivery/Measure.ps1',
        'Tests/Performance97/Session.ps1','Tests/Performance100/FramesSession.ps1',
        'Tests/Performance100/LiveTrace.h','Tests/Performance100/LiveCore.c'
    git -C $root --no-replace-objects diff --quiet $baseline -- @controls
    if ($LASTEXITCODE) { throw 'Native or historical control changed' }
    $dirty = git -C $root status --porcelain -- Source Bridge Content Config Lumenlife.uproject
    if ($LASTEXITCODE -or $dirty) { throw 'Use a clean runtime checkout' }
}

function Test-ReturnControls([string]$Out) {
    # The reviewed 12.8 schedule and seven ordered native traces are
    # identical for both renderer changes, down to the individual bytes.
    $expected = @{
        'Plan.json' = '09772007D9E74E83AA89F2CA7B4C0AEE496125DA68F5FBE681DD3898D043788C'
        'Fixture.csv' = 'A1A4AB83648EE61F168E753306042EF9E02C9F22069528FE07ECA355B310B9D4'
    }
    foreach ($file in $expected.Keys) {
        if ((Get-FileHash -LiteralPath "$Out/$file").Hash -cne $expected[$file]) {
            throw "Changed elapsed control $file"
        }
    }
}
