# Generate a study-only C11 bridge. Include the output directory first,
# followed by the project root, Bridge and Bridge/Core. No in-place edits.
[CmdletBinding()]
param([Parameter(Mandatory)][string]$Out)
$ErrorActionPreference='Stop'
$root=Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$generated=Join-Path $Out 'Bridge'
if(Test-Path -LiteralPath $generated){throw 'Supply scratch output without an existing Bridge'}
New-Item -ItemType Directory -Path "$generated/Core" | Out-Null

function Write-MealSource([string]$File,[System.Collections.IDictionary]$Sites){
    $source=(Get-Content -Raw -LiteralPath "$root/Bridge/$File").Replace([string][char]13,'')
    foreach($key in $Sites.Keys){
        # Multiline literals inherit the script's checkout line endings.
        $anchor=$key.Replace([string][char]13,'')
        $replacement=$Sites[$key].Replace([string][char]13,'')
        if([regex]::Matches($source,[regex]::Escape($anchor)).Count -ne 1){
            throw "Review the meal hook in $File at $anchor"
        }
        $source=$source.Replace($anchor,$replacement)
    }
    Set-Content -LiteralPath "$generated/$File" -Value $source -Encoding utf8 -NoNewline
}

Copy-Item -LiteralPath "$PSScriptRoot/MealRecords.h","$PSScriptRoot/MealHooks.h","$PSScriptRoot/MealCore.inc" -Destination "$generated/Core"
Write-MealSource 'LumenCore.c' ([ordered]@{
    '#include "Core/engine.c"'='#include "Core/MealRecords.h"
#include "Core/engine.c"'
})
Add-Content -LiteralPath "$generated/LumenCore.c" -Value ("`n"+'#include "Core/MealCore.inc"') -Encoding utf8

Write-MealSource 'Core/engine.c' ([ordered]@{
    '#include "wild.h"'='#include "MealHooks.h"
#include "wild.h"'
    'if(activeContext->shore.rules)activeContext->shore.generation[i]++;'='if(activeContext->shore.rules)activeContext->shore.generation[i]++;
    if(mealState)meal_arrive(i);'
    '}
}
#include "influence.h"'='}
  if(mealState)meal_reject(type);
}
#include "influence.h"'
    'a->ageLimit=HZ*(138+68*rnd()+a->gene[2]*32);'='a->ageLimit=HZ*(138+68*rnd()+a->gene[2]*32);
  if(mealState)meal_admit(slot(a),p?slot(p):-1);'
    'tide_remove(i,s.n-1);'='if(mealState)meal_remove(i,s.n-1);
      tide_remove(i,s.n-1);'
    'a->energy-=cost;a->reward-=cost;'='if(mealState)meal_charge(slot(a),cost);
  a->energy-=cost;a->reward-=cost;'
    'habitat_used(p->x,p->y,1);'='if(mealState)meal_before(slot(a),i);
        habitat_used(p->x,p->y,1);'
    'float value=gain(a,nutrition,1,0);'='float value=gain(a,mealState?meal_offer(slot(a),i,nutrition):nutrition,1,0);
        if(mealState)meal_paid(slot(a),i,value);
        '
    'p->type=0;record(PAIR'='if(mealState)meal_depart(i,MEAL_EATEN,a->id);
        p->type=0;record(PAIR'
    'if(s.tick-p->birth>HZ*(p->type==2?112:86))p->type=0;'='if(s.tick-p->birth>HZ*(p->type==2?112:86)){
      if(mealState&&p->type)meal_depart(i,MEAL_EXPIRED,0);
      p->type=0;
    }'
})
Write-MealSource 'Core/influence.h' ([ordered]@{
    'if(p->type==1 && d2(p->x,p->y,x,y)<sq(ZONE_RADIUS))p->type=0;'='if(p->type==1 && d2(p->x,p->y,x,y)<sq(ZONE_RADIUS)){
        if(mealState)meal_depart(i,MEAL_BLIGHT,0);
        p->type=0;
      }'
})
Write-MealSource 'Core/wild.h' ([ordered]@{
    'return base*habitat*(1.21f'='if(mealState&&p->type==1)meal_base(base,base*habitat);
  return base*habitat*(1.21f'
})
Write-MealSource 'Core/brain.h' ([ordered]@{
    '#ifdef LL_TEST_SCAN'='#define LL_TEST_SCAN(actor,vision) if(mealState) meal_view(slot(actor),vision)
#ifdef LL_TEST_SCAN'
    '#ifdef LL_TEST_LIGHT'='#define LL_TEST_LIGHT(index,kind,distance,vision) if(mealState && !(kind) && (distance)<sq(vision)) meal_visible(index,distance)
#ifdef LL_TEST_LIGHT'
    '#ifdef LL_TEST_SCENT'='#define LL_TEST_SCENT(actor,index,remains,cue) if(mealState) meal_decision(slot(actor),index,remains?remains->id:0,cue)
#ifdef LL_TEST_SCENT'
})
Write-MealSource 'Core/working_shore.h' ([ordered]@{
    'm->x0,m->y0,m->x1,m->y1};'='m->x0,m->y0,m->x1,m->y1};
        if(mealState)meal_push(m->light-1);'
})
