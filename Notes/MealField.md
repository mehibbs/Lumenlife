# A mixed diet in 48 free seas

In Sea 71038, #32 absorbed 10.0446 energy from a grain at tick 1,002.
At 1,193, a fleck yielded 9.8282. With balanced digestion at the same
two mouths, both would have yielded 9.9364. The inherited instruction
helped at one meal and cost energy at the other.

That trade-off occurred within at least one life in **all 48 seas**.
Both kinds of light fed animals automatically. No new signal told an
animal which kind it was approaching. Different returns establish
differential digestion. They cannot establish a preference, a learned
strategy or a population advantage.

## Which comparison answers which question?

The [fixed-input study](LightMeals.md) changed the offer on one meal at
a time. Here, a new [research copy](../Tests/MealCore/MealCore.inc) let the
actual credit affect the next step and every later generation. Each
founding began balanced. Each bud could shift its allocation by an eighth
in either direction. Flecks supplied 90% component A and grains 10%.
Both had the same chance of replacing a newly allocated solitary light.
The supply process and gross value at each feeding site stayed unchanged.

For every actual bite on the new trajectory, the reader also calculated
the ordinary gain at the same pre-meal energy. The hypothetical credit
never entered the world. The table compares those two gains. A higher
offer can tie when the eater has little room left.

| Solitary meals | 71001–71024 | 71025–71048 | All |
| --- | ---: | ---: | ---: |
| Contacts | 80,496 | 79,016 | 159,512 |
| More absorbed | 19,472 | 22,179 | 41,651 |
| Less absorbed | 19,516 | 21,726 | 41,242 |
| Equal | 41,508 | 35,111 | 76,619 |
| Changed offer hidden by the cap | 674 | 752 | 1,426 |
| Zero gain | 9 | 6 | 15 |
| Mean sum of changes per sea | −0.6543 | +2.6856 | +1.0156 |

The two blocks gave opposite signs for the mean sum. These conditional
differences do not measure the effect on a freely evolving population.
For that question we paired whole seas against the earlier histories.
The original and altered trajectories could diverge after a single bite.

## What arrived and what was available

The [source budgets](Data/11.2/Field/Budget.csv) balance every item.
There were 211,460 solitary and 20,095 pearl allocation attempts, all
successful. The native allocator assigns a source only after success.
The fleck fraction varied from 48.0% to 51.9% by sea. A light had no
fixed incoming energy value until it reached a feeding site.

| Final counts | Flecks | Grains | Pearls |
| --- | ---: | ---: | ---: |
| Arrivals | 105,943 | 105,517 | 20,095 |
| Eaten | 79,972 | 79,540 | 5,761 |
| Expired | 24,428 | 24,384 | 13,352 |
| Still present | 1,543 | 1,593 | 982 |
| Pushed at least once | 2,914 | 2,890 | 0 |
| Gross energy at solitary contacts | 978,938 | 972,885 | — |
| Lost to saturation | 11,333.70 | 10,873.69 | — |
| Absorbed energy | 1,056,299.87 | 1,049,941.07 | 163,291.33 |

Habitat and digestion modify gross contact value. The budget includes
base, conversion ceiling, ordinary and actual offers, saturation,
unused headroom and fertility debited. The pearl rows use source zero
and omit conversion by filling those columns with zero. Their actual
credit is in `pairEnergy` in the [checkpoint table](Data/11.2/Field/Stops.csv).
Remains contributed another 102,412.81. Gifts and drains are separate.
Movement cost totalled 1,463,963.41 including grip and load. Signalling
cost another 123,178.11. Neither effort was deducted again.

Across 114,678 pushes, 5,804 distinct solitary lights moved and 5,405
of them were eaten. The creation key stayed with the item. Four seas
went empty. Replacement populations ate 294 solitary lights from an
earlier era. At tick 6,070 in Sea 71008, for example, #70 ate a fleck
from slot 91, generation 2, created at 5,737.

Across 7,467,308 [decisions](Data/11.2/Field/Exposure.csv), both profiles
were in range 4,743,634 times. Weighting each sea equally gives 64.50%
of decisions. Remains displaced a solitary-light reading 124,934 times.
`enteredA` and `enteredB` count an item when it first appears in range
since the previous decision, including a new generation in a reused
slot. The controller still receives a single direction without a label.

Of [17,128 lives](Data/11.2/Field/Opportunity.csv), ten had no recorded
decision with a solitary light in range. Five of those had no decision
by the cutoff. In 940 lives no solitary light paid any energy. Both
profiles paid in 14,458 lives.
In 7,500 lives one meal improved and another worsened. Of 15,568 buds,
8,905 had nonzero allocation. The [first two-link examples](Data/11.2/Field/Families.csv)
include #76 → #84 → #97 in 71001, all with +1 eighth. In all, 6,191 buds
completed two successive unchanged transmissions of nonzero allocation.
The [population table](Data/11.2/Field/Population.csv) retains dead lines
and the children too young for a complete 120-second window. The earlier
strict feeding screen had zero overlap ticks.

## What remains uncertain

The [135 paired margins](Data/11.2/Field/Margins.csv) use the frozen
[protocol](../Tests/MealField/Protocol.md). Each of 15 measures was
checked in both blocks and together against each distinct reference.
The physical parent 110 also represents the verified neutral copies.

| Reference | Pooled clear | Pooled unresolved | Pooled harm |
| --- | ---: | ---: | ---: |
| Ordinary wild, 3 | 3 | 12 | 0 |
| Working Shore, 100 | 1 | 14 | 0 |
| Endless Forms, 110 | 2 | 13 | 0 |

All 13 negative point estimates remained unresolved.

* **First block, seven.** Shared shade at 10 and 30 minutes against
  each of 3, 100 and 110. Births at 10 minutes against 100.
* **Second block, three.** Shelter incidence at 12 minutes against 3
  and 110. Effective original founder lines at 10 minutes against 100.
* **Pooled, three.** Shared shade at 10 and 30 minutes against 100 and
  at 10 minutes against 110. At 10 minutes the mean was 134.65 credits
  against 154.50 for 110. The margin above 90% of the parent was −4.40
  credits, with interval −41.70 to +32.45.

No comparison [repeated an unresolved negative estimate](Data/11.2/Field/Warnings.csv)
on the same control, measure and horizon in both blocks. Against 110
only sustained turning cleared at both horizons. At 30 minutes mean
total food fell from 51,949.79 to 49,415.52. Its margin above 90% of
the parent was +2,660.71 with interval −523.99 to +5,849.64. These
previously observed seas support taking the mechanism to technical tests
as an optional experiment. They leave substantial ecological uncertainty.

## Recheck the evidence

The [pilot](Data/11.2/Field/PilotStops.csv) compared balanced, inert and
active copies with a separate native reference. Arm 0 fixed allocation
at zero. Arm 1 inherited a marker without changing digestion. Both
matched the reference at every tick. Arm 2 used strength 0.5. Its
[physical and random differences](Data/11.2/Field/Divergence.csv)
occurred on distinct ticks. `sideHash` covers a research record including
observer run ID 1. It is comparable only under that same observer identity.
The study used native rule 110 throughout, with candidate label 112 in
the paired analysis. The archive is a reference for later implementation
checks, independent of a player save or menu.

The short suite checks the historical estimator, constructed receipts
and stored results. The second command reads only the archived data.

```powershell
./Tests/MealField/Run.ps1
node Tests/MealField/Review.cjs Archive
```

For a full reproduction use the research source and runner together
at `a74b2162fb41e16aa4fe7a2ae38b0d44ac583c88`. Use fresh tags for
the first two commands. The full run used the exact pilot binary from
`d71749169a8dd0a19df3f0e45bc51e2d37f2f503`. Its 1,382,400 active steps
produced 147 raw CSVs totalling 48,973,518 bytes. The final command
regenerates the tables from saved raw records, including independent
reconstruction of each keyed draw and native float credit.

```powershell
./Tests/MealField/Run.ps1 -Phase Pilot -Tag MixedPilot
./Tests/MealField/Run.ps1 -Phase Survey -PilotTag MixedPilot -Tag MixedField
./Tests/MealField/Run.ps1 -Phase Check -PilotTag MixedPilot -Tag MixedField
```

[Trace digests](Data/11.2/Field/Traces.csv) cover each sea's items,
meals and lives. [Examples](Data/11.2/Field/Examples.csv) keep the first
available case in native order in each category. [Activity](Data/11.2/Field/Activity.csv)
and [block summaries](Data/11.2/Field/Blocks.csv) keep the denominators.
No extra seeds or extra time were added to find a favourable outcome.
