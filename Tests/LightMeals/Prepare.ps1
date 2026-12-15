# The pilot and recording share the same native meal and disposable price trials.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Out, [switch]$Record)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$code = Get-Content -Raw -LiteralPath "$root/LumenCore/Core/engine.c"

# Extract the entire solitary path before inserting any observers. Only the
# offer to gain changes on these copies. Accounting uses the original amount.
$begin = '/* TEST:solo-begin */'
$end = '/* TEST:solo-end */'
$offer = '/* TEST:solo-offer */'
$paid = '/* TEST:solo-paid */'
$last = -1
foreach ($site in $begin, $offer, $paid, $end) {
    $position = $code.IndexOf($site)
    if ($position -le $last -or $position -ne $code.LastIndexOf($site)) {
        throw "Review solitary boundary $site"
    }
    $last = $position
}
$start = $code.IndexOf($begin) + $begin.Length
$bite = $code.Substring($start, $code.IndexOf($end) - $start)
$bite = $bite.Replace($offer, 'const float ordinary=nutrition; nutrition=price(base,nutrition,partA,units,strength,&offered);')
$bite = $bite.Replace($paid, 'nutrition=ordinary;')

$sites = [ordered]@{
    '/* TEST:before-light-search */' = 'attempt(type);'
    '/* TEST:light-generation */' = 'arrive(i);'
    '/* TEST:after-tide-birth */' = 'admit(slot(a),p?slot(p):-1);'
    '/* TEST:after-tide-remove */' = 'remove_actor(i,s.n-1);'
    '/* TEST:movement-charge */' = 'charge(slot(a),cost);'
    '/* TEST:before-lab-gain */' = 'if(!copying)'
    $begin = 'before_meal(slot(a),i);'
    $offer = 'const float ordinary=nutrition; nutrition=marker(nutrition);'
    $paid = 'nutrition=ordinary; paid(slot(a),i,nutrition,value);'
    '/* TEST:pair-consumed */' = 'depart(i,0);'
    # Keep the observation and the clear inside the native expiry condition.
    '/* TEST:light-expiring */' = '{if(p->type)depart(i,1);'
    '/* TEST:light-expired */' = '}'
}
if ($Record) {
    $sites['/* TEST:after-tide-birth */'] += 'note_admission(slot(a));'
    $sites[$paid] = 'note_single(slot(a),i,value);' + $sites[$paid]
    $sites['/* TEST:pair-paid */'] = 'note_pair(i,a->id,near->id,value,otherValue);'
    $sites['/* TEST:remains-paid */'] = 'note_remains(a->id,r->id,amount);'
    $sites['/* TEST:drain-paid */'] = 'note_drain(a->id,b->id,q,credited);'
    $sites['/* TEST:gift-paid */'] = 'note_gift(a->id,b->id,q);'
    $sites['/* TEST:mouth */'] = 'note_mouth(slot(a),radius+7);'
}
foreach ($site in $sites.Keys) {
    if ([regex]::Matches($code, [regex]::Escape($site)).Count -ne 1) {
        throw "Review meal observer at $site"
    }
    $code = $code.Replace($site, $sites[$site])
}
New-Item -ItemType Directory -Path "$Out/Core" | Out-Null
Copy-Item -LiteralPath "$root/LumenCore/LumenCore.c" -Destination $Out
Set-Content -LiteralPath "$Out/Bite.inc" -Value $bite -Encoding utf8
Set-Content -LiteralPath "$Out/Core/engine.c" -Value $code -Encoding utf8 -NoNewline
