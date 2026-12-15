# Free digestion on copies

Run `./Tests/MealCore/Run.ps1` on Windows with the C++ desktop tools and
a Windows SDK. The runner creates a fresh directory under `Saved/MealCore`.
It builds a separate unmodified rule 110 DLL and a single-threaded C11
experiment. Both use active research counters and strict floating point.
No new rule, save format or controller input is installed in the game.

## Reuse the bridge

From the project root, choose a scratch directory without a `LumenCore`
subdirectory. Pass it to the [patcher](Patch.ps1).

```powershell
$root=(Get-Location).Path
$out=Join-Path $root "Saved/MealCore/$([guid]::NewGuid().ToString('N'))"
./Tests/MealCore/Patch.ps1 -Out $out
```

Compile the caller as one translation unit. Put `$out` first in the
include path, then `$root`, `$root/LumenCore`, `$root/LumenCore/Core`. Use
`/TC /std:c11 /fp:strict /MD` with assertions enabled. The generated
source includes [MealRecords.h](MealRecords.h) and the reviewed
[conversion](../../LumenCore/Core/food_yield.h). It checks each hook against
the original text before inserting it.

```c
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define LL_LAB 1
#include <LumenCore/LumenCore.c>

static LLContext world;
static MealState state;
static MealTick events;
static LLShoreTick shore;

int main(void){
    configure("active");
    if(!meal_init(&world,&state,&events,71038,MEAL_ACTIVE,1))return 1;
    // Read all 30 admissions and 58 allocations on events.tick == 0.
    if(!meal_step(&world,&state,&events,&shore))return 1;
    return !(events.complete && shore.scope.complete);
}
```

Use a nonzero observer run ID. `meal_init_catalogue` takes the same
arguments and a final `const LLFoodCatalogue *` for alternative tables,
including the existing seeded patch or three-source fixtures.
`meal_nudge(&world,&state,&events,kind,x,y)` observes a paused input.
Use the wrappers for every operation on a studied copy. Direct native
calls have no bound food state. A zero result invalidates the operation.
Discard a failed step and its partial events.

| Arm | Founders | Birth instruction | Applied amount |
| --- | --- | --- | --- |
| 0 · MEAL_BALANCED | Zero | Fixed zero | Zero |
| 1 · MEAL_MARKER | Zero | DIG/1 draw | Zero |
| 2 · MEAL_ACTIVE | Zero | Same keyed draw | Signed units / 8 |
| 3 · MEAL_STANDING | Symmetric variation | Same keyed draw | Signed units / 8 |

The mixed table assigns each successful solitary allocation one source
and one profile at equal probability. Its two profiles contain 900 and
100 parts per thousand of component A. Strength is 0.5 at the native
gain site. The ordinary habitat debit, energy cap, reward, teaching,
meal count, removal, sweep and other foods remain in native order.
The price helper takes the original habitat-adjusted base and ordinary
offer. It never consumes a world draw.

### Read the records

Read each array only up to its count, including the initialisation frame.
For exact interleaving, install `meal_listen(sink,user)` before
initialisation. The synchronous sink receives `(user,events,event,index)`
for the just-written row. Call `meal_listen(NULL,NULL)` to detach. The
sink is read-only. Do not advance, modify or swap worlds inside it. A
callback arrives before frame completion. Retain observations only after
the enclosing operation succeeds.

* `birth` and `death` give admission, biological birth and removal on
  the current era. A replacement founder can act on its entry tick.
  `gene.units` preserves an inert marker. `applied` is in integer eighths.
  Unchanged copies keep their origin serial. Slot compaction also moves
  the actor's previous exposure bits.
* `supply` has one arrival or rejection per attempted allocation.
  A rejection has no slot, generation, source or profile. Pearls carry
  native identity with zero source and profile. Expiry, eating and
  blight each close the original item once. A solitary bite also has a
  `meal` record, so count that removal just once. `push` joins the
  immutable arrival to the native effect, including before and after XY.
  An item from a previous era keeps its creation era.
* `exposure` records each actual decision before the turn. The count
  arrays use ascending profile ID in the admitted catalogue. `available`
  is strictly inside the vision radius. `outside` is the subset beyond
  or at automatic mouth range. `entered` counts items newly in view since
  that actor's previous decision, including replacements in reused slots.
  Time between decisions is unsampled. `nearest` precedes occlusion.
  A nonzero `remains` identifies the replacement. `attenuation` is the
  actual receptor value after that substitution. None of these records
  adds a cue to the controller.
* `cost` gives native movement and emission charges. The native
  `shore.effort` terms are already in movement. `meal` gives a
  same-contact ordinary credit after the cap alongside gross, base,
  ceiling, ordinary offer, actual offer and credit, saturation, unused
  headroom, fertility debit and origin. Actual credit is the return from
  `gain`, which can be zero. Contact feeding alone establishes no choice.

### Deterministic boundary

Keep each trusted in-memory `LLContext` (2,837,384 bytes), `MealState`
(42,424 bytes) and research counter bank together. Use `meal_hash` for
the sidecar including run and arm. Compare the world and component
hashes separately. The stepper checks context binding and current
identities. These checks do not authenticate arbitrary external bytes.
The 219,192-byte `MealTick` and 50,228-byte `LLShoreTick` are reusable
outputs. No callback pointer is stored in a checkpoint. Calls are
serial. When interleaving arms restore each lab bank, as in [Pilot.c](Pilot.c).
The actor history and exposure oracle in [Audit.inc](Audit.inc) are
pilot-only, with a bound of 511 serials. The bridge uses live capacities.

## Pilot evidence

The [18 checks](Expected.csv) use 71001, 71038 and 71013 in order
through 9,600 ticks with an earlier stop at 1,920. Both neutral copies
matched every native byte, RNG, shore receipt and active lab counter at
every tick. The [archived controls](../../Notes/Data/11.2/Meals/Stops.csv)
and [supply ledger](../../Notes/Data/11.2/Meals/Supply.csv) also matched.
The first attempted replay stopped on an incorrect sweep-list index in
the observer. Using the light slot from the winning move fixed the
observer. The pilot was restarted from initialisation.

| Sea | First changed credit | Ordinary → actual | First RNG difference | Higher / lower credits on active history |
| --- | --- | --- | ---: | ---: |
| 71001 | #51 at 3,275 | 9.52647 → 9.39779 | 3,665 | 47 / 32 |
| 71038 | #32 at 1,002 | 9.93642 → 10.04460 | 1,388 | 193 / 178 |
| 71013 | #33 at 612 | 9.75597 → 9.63877 | 908 | 114 / 98 |

The first changed credit was the first physical difference in each
sea. Subsequent comparisons of gain and loss use the same actual
contact and starting energy in the **active** history. Population,
supply and behaviour can diverge. Three historical pilots cannot
establish a fitness advantage or ecological safety.

The test rebuilt item identity and exposures independently of the
compact slot bitsets. The neutral 71013 history included 98 solitary
meals from an earlier era. Replaying 227 individual ticks without a
callback reproduced the complete data, including two reset steps and
25 pushes. Thirty mismatched metadata cases failed before movement.
Separate fixtures verified varied founders, a third source, failed
catalogue admission, a full pool, bloom, blight and same-tick reuse.
The standing sample used only the first 96 ticks of 71038 and never
enters the free-arm counts.
