# What did the reed bring within reach?

**A held reed brought a food light into its holder’s reach in 47 of 48 Working Shore seas. Moving food out of reach was much more common.** Across 106,215 displacements, the holder gained immediate reach 241 times and lost it 6,961 times. A light could move repeatedly. These counts describe changes in geometry. To find out whether the population ate more, we let matched seas run for half an hour.

## One tick and one light

In Working Shore, a moving reed can push a single light after ordinary feeding. A point on the reed must be moving into the light. The push follows that point’s motion for the remainder of the tick, up to two simulation units. The solver checks both tips and the width, chooses the earliest contact with a stable slot tie break, and rejects moves that might change the feeding habitat or cross the waterline. There is no extra feeding pass.

For each move we copied the world immediately after the tick. We put just that light back, kept all the other moves, and advanced the copy one tick. At the holder’s next feeding opportunity we tested the old and new positions against **the same mouth** after body separation. A light is within reach when the squared distance is strictly less than the squared feeding radius. Another animal may already have eaten it. A holder can also consume a light and absorb nothing.

| Half-hour block | Distinct lights moved | Moves | Reach gained | Reach lost | In reach at both positions | Out at both | Unscored |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 71001–71024 | 2,971 | 57,699 | 122 | 3,376 | 800 | 53,385 | 16 |
| 71025–71048 | 2,751 | 48,516 | 119 | 3,585 | 702 | 44,091 | 19 |
| All 48 | 5,722 | 106,215 | 241 | 6,961 | 1,502 | 97,476 | 35 |

The 35 unscored moves include 26 expiries, five absent mouths and four final-tick moves. Each of Seas 71032 and 71038 had two moves on the final tick. Checking a tick beyond the window would change the denominator. [Motion.csv](Data/10.0/Field/Motion.csv) includes all moves, even those without a score. It also records 5,388 habitat or boundary vetoes, 106 accepted moves with competing reeds, 831 moves between fertility footprints and zero unresolved contacts.

Pooling moves gives 2.27 gains and 65.54 losses per thousand moves. Averaging each sea’s rates equally gives 3.28 gains and 64.08 losses per thousand. The distinction matters because the number of moves ranged from 178 to 8,351 per sea. **71027** had 455 moves, zero gains and 35 losses. **71036** was the one sea with more gains than losses, three against one.

## Why a later meal can mislead

In **ordinary Sea 71001**, Lume #47 swept reed #122 across light #260 at tick 4,511. The light had appeared at tick 4,266. One tick later #47 ate it and absorbed 15.27 energy. The light had stayed in exactly the same position. This ordinary sea had no reed displacement rule.

The [ordinary pilot](Data/10.0/Field/Pilot.csv) counted all retained hauls in 71001–71004, including the first tick of a new grip. The reader examined 64,698,593 combinations of a held reed and a surviving single light. Of these, 49,803 passed within 14 units of the edge. At the point-light scale, 5,438 intersected the moving reed. Only 684 entered from outside during that tick. The other 4,754 started overlapped. In Sea 71002, reed #156 missed light #291 by about 0.004 units at tick 11,995.

For each of 756 distinct lights we followed the first intersection for up to 96 ticks. The holder ate 637, someone else ate 28, two expired and 89 remained uneaten. All of that happened under ordinary rules. A later meal by itself gives little evidence that a push helped. Neither this census nor the one-tick comparison establishes learning, intent or a lasting food benefit.

The pilot’s `scale` adds 0, 2, 4 or 7 units to half the reed width. Only zero matches the field rule. Each row for a seed reuses the same hauls. `readyPairs` counts free-hand, reachable-reed and nearby-light combinations at the previous completed tick. `passedPairs` counts those for actors ending the next tick without a grip, including deaths. The post-feeding census treats a newly released reed separately from a held sweep. Entry times, local speeds and angles to the holder use the lower median over entries, in ticks, simulation units per tick and radians.

An independent continuous sweep calculation agreed with all 3,371 winners selected by the accelerated solver on the recorded poses with terrain held flat. That check isolates contact and arbitration. The field runs used real terrain and allowed earlier moves to change the next sweep.

## What changed across whole seas?

We ran the same seeds with ordinary wild rules and Working Shore V1, using the ordinary learner in both. The two seas first differed at a displacement between ticks 3,731 and 7,105. Their random states diverged later. Whole-sea differences include every subsequent change in feeding, encounters, births, deaths and occupancy. The [protocol](Data/10.0/Field/Protocol.md) fixed the measures after the four-sea pilot. Both blocks were previously studied. The pilot seeds remain in the first block once each.

| Measure at 30 minutes unless marked | Ordinary | Working Shore | Paired change and 95% interval |
| --- | ---: | ---: | ---: |
| Food absorbed per 100 Lume-seconds | 85.71 | 85.55 | −0.17 [−1.56, +1.21] |
| Cost per 100 Lume-seconds | 57.64 | 57.81 | +0.17 [−1.38, +1.61] |
| Births | 338.46 | 338.15 | −0.31 [−14.98, +14.19] |
| Survival through 60 seconds | 97.16% | 97.31% | +0.15 points [−0.38, +0.68] |
| Effective original founder lines | 1.002 | 1.033 | +0.031 [−0.117, +0.187] |
| At least one extinction | 8.33% | 10.42% | +2.08 points [−12.22, +15.85] |
| Sustained turning | 0.121% | 0.130% | +0.008 points [−0.029, +0.050] |
| Shared shade credits | 2,621.58 | 2,701.02 | +79.44 [−173.00, +311.71] |
| First shared shelter by minute 12 | 85.42% | 85.42% | 0.00 points [−17.91, +17.91] |

The food-rate estimate went in opposite directions in the two blocks, −1.01 and +0.68 per 100 Lume-seconds. In one secondary comparison, the mean of the lower median energies of living animals fell from 54.14 to 52.36, a change of −1.78 [−3.57, −0.05]. Several endpoints were examined and each interval applies to its own measure. The energy result warrants follow-up. The older feeding specialisation screen found zero qualifying overlap ticks in either arm.

### Which limits did the comparison clear?

The [15 preservation checks](Data/10.0/Field/Margins.csv) compare each rule against a practical limit. A positive lower bound clears the check. No interval lay entirely beyond a harm limit. **Five of the pooled limits remain unresolved.**

| Block | Cleared | Unresolved at 10 minutes | At 12 minutes | At 30 minutes |
| --- | ---: | --- | --- | --- |
| 71001–71024 | 10/15 | Founder lines, extinction | Shelter | Founder lines, extinction |
| 71025–71048 | 9/15 | Extinction, shared shade | Shelter | Extinction, turning, shared shade |
| Pooled | 10/15 | Founder lines, extinction | Shelter | Founder lines, extinction |

In the first block extinction increased by **8.33 percentage points** at both 10 and 30 minutes, above the five-point limit. Seas 71010 and 71013 emptied only under Working Shore. The repeat estimate moved the other way, −4.17 points. Sea 71032 emptied only under ordinary rules. Repopulation left the lost founder lines at zero. At 12 minutes, 41 seas in each arm had reached a shelter, with three pairs favouring each arm. Equal totals still allow a meaningful delay.

The data support a repeatable physical change. The large excess of reach losses, mixed food rates and unresolved margins leave the case for a population benefit open.

## Check the records

Use PowerShell 7 and Node.js 24 from the repository root. The first two commands reanalyse the stored observations without advancing any sea. Native runs also require MSVC and a Windows SDK as described in [Build](Build.md).

```powershell
./Tests/WorkingShore/Run.ps1 -Phase Check
./Tests/WorkingShore/Run.ps1 -Phase Controls
./Tests/WorkingShore/Run.ps1 -Phase Fixtures
./Tests/WorkingShore/Run.ps1 -Phase Pilot -Verify
./Tests/WorkingShore/Run.ps1 -Phase Solver -Verify
./Tests/WorkingShore/Run.ps1 -Phase Field -Workers 2 -Verify
```

The [runner](../Tests/WorkingShore/Run.ps1) keeps raw outputs under `Saved/Shore100F`. Pilot runs the ordinary Sea 709 smoke check before the four ordinary seas. Solver reads those saved poses. Field verifies the first four pairs before continuing to 71024 and checks the first block before the repeat. The two native passes agree at all 384 checkpoints. All 192 ordinary endpoints match the [9.0 field record](Data/9.0/Field/Field.csv). Controls reproduces all 60 historical margin rows, including both earlier development blocks, their pooled result and the archived confirmation study.

- [Field.csv](Data/10.0/Field/Field.csv) has one row per seed, rule and cumulative tick. Use rule 3 for ordinary and 100 for Working Shore. `firstSplit` and `firstDraw` refer to the pair. Zero means no difference seen through that tick. Displacement columns are zero under rule 3. `lights` counts distinct slot, birth and generation combinations. `footprints` counts changes of the four-cell fertility neighbourhood. `held` counts retained reed-ticks and `topHeld` is the largest individual share in ticks.
- [Effects.csv](Data/10.0/Field/Effects.csv) reports Working Shore minus ordinary, with seeds weighted equally. Rates use 100 Lume-seconds, and percentages use points for differences. Food includes absorbed singles, pearl shares and remains. Cost includes movement, upkeep and signalling. The grip and load subtotals cover retained hauls and are already included. Energy per life counts deaths as zero. Living energy quantiles use the sorted value at zero-based index `floor(p × (population − 1))`. A missing rate in either arm withholds the estimate and records the number of affected pairs.
- [Production.c](../Tests/WorkingShore/Production.c) checks the common beginning, the first split and immediate reach. [Field.c](../Tests/WorkingShore/Field.c) runs the same rules with the historical counters. [Compare.cjs](../Tests/WorkingShore/Compare.cjs) pairs by seed and checkpoint. [Study.cjs](../Tests/WorkingShore/Study.cjs) rebuilds the summaries.
