# What does a stronger grip cost?

**The body experiment failed the field safety check.** After half an hour, animals in the inherited-allocation seas had earned 37% fewer shared shade credits than in the original Working Shore seas. The loss appeared in both 24-sea blocks and was already evident when capacity was fixed. A stronger grip could help in a particular position, but we found no consistent direction of selection across blocks.

## When reach and propulsion pull in different directions

In a controlled test, a two-pair adult could bring its front pair to a shaft one body radius away only when it had extra capacity at the front. Loading that same pair left less capacity for propulsion. With a heavy reed on level ground, the speed multiplier fell from 0.219 under equal allocation to 0.079 with the front bias.

That comparison asks two separate questions. Can the pair reach the shaft? What happens if we put the same load on that pair? The load test includes bodies that missed the pickup. It does not describe a sequence of decisions in a living sea.

## An opportunity the original test missed

The [geometry fixture](../Tests/BodySelection/Geometry.c) held body size, power and shaft placement fixed within each comparison. Allocation ranged from −1 at the rear to +1 at the front. We tested every pair of a two-, three- or four-pair body at birth and maturity, facing both ways on a slope, on level ground, at the waterline and in open water. Each case had a lateral mirror and three load conditions. These 540 sets reuse bodies and scenes.

The original pickup probe put the horizontal reed one body radius to the side of the neutral pair’s target. **Neutral allocation missed in all 540 cases.** Both extremes could improve on that result. Neither could do worse. The probe alone could not reveal what extra reach cost elsewhere.

We kept this failure and repeated the geometry at four additional distances. The table compares **each** extreme with neutral. The two extremes give equal totals because the fixture covers front and rear pairs symmetrically.

| Shaft distance in body radii | Additional reachable cases | Previously reachable cases lost | Ties |
| ---: | ---: | ---: | ---: |
| 0.50 | 0 | 0 | 540 |
| 0.75 | 0 | 180 | 360 |
| 1.00, original | 180 | 0 | 360 |
| 1.25 | 0 | 0 | 540 |
| 1.50 | 0 | 0 | 540 |

For the separate load check, the reed centre sat half a radius to the side, with its centre gripped. The light reed had half-length 14 and width 6. The heavy reed had half-length 27 and width 10. There were no links. The dry fraction was 0 in water, 0.5 at the edge and 1 on land. The uphill and downhill grades were +0.6 and −0.6 with a mirrored cross-slope of magnitude 0.25.

Either extreme raised propulsion relative to neutral in 126 cases, lowered it in 194 and tied in 220. The multiplier already includes material drag. It measures one component of motion. There was no energy or reproduction outcome in this fixture. Reversing the fore-aft axis, grip, bias, load and grade together preserved propulsion and reversed the sign of the tilt. Changing grade under full buoyancy left propulsion unchanged. Removing the load restored the free pose.

[All fixed comparisons](Data/10.1/Fixtures/Contrasts.csv) · [Distance sensitivity](Data/10.1/Fixtures/Distances.csv)

### One move with the same controller

The [movement test](../Tests/BodySelection/Motion.c) used a single founding controller from Sea 71001 on synthetic terrain. Each set started from the same body, random state and shaft within a load condition. The ground used an integer height grid with longitudinal grades of ±0.6 and cross-slopes of ±0.3 on the inclines. We measured the distance travelled and the actual energy debit over one move, before feeding or release.

| Each extreme against equal allocation | Farther | Shorter | Same distance | Lower cost | Higher cost | Same cost |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Hold motor outputs fixed | 126 | 194 | 40 | 0 | 0 | 360 |
| Let the same network sense and decide | 122 | 198 | 40 | 160 | 160 | 40 |

The 180 free conditions per setting showed no difference in distance or cost. The [360 loaded comparisons](Data/10.1/Fixtures/Loaded.csv) per setting showed movement gains and losses for both extremes. The unchanged motor cost with frozen controls is an important limit on interpretation. The mechanical penalty can slow movement without a second energy charge. No allocation won everywhere.

## What passes to the next generation?

The [short admission check](../Tests/BodySelection/Legacy.c) recorded the first three-generation chain in Sea 71001 under rule 101. The sequence was verified before the new movement rules were activated and again with them in place. All these births preceded the first reed. The founding animal entered the record already 156 ticks old. All three animals had four limb pairs, and we observed each one unladen in deep water at its own first tick of maturity.

| Lume | Parent | Entry tick | Mature tick | Inherited bias | Change from parent |
| --- | --- | ---: | ---: | ---: | ---: |
| #28 | Founder | 0 | 318 | −0.1930 | — |
| #32 | #28 | 401 | 873 | −0.2956 | −0.1026 |
| #39 | #32 | 1,093 | 1,581 | −0.2291 | +0.0664 |

An [independent calculation](../Tests/BodySelection/Pedigree.cjs) reproduced each founder draw and all 12 child mutations in both the marker and inherited arms through tick 1,920. The fixed and marker controls had different body hashes but identical physical records on every tick. There was no disagreement between the recorded bias and the parent value plus the signed mutation, reflected at the bounds. No child in this short sample needed reflection. Separate arithmetic fixtures exercise both bounds.

The same reader followed the two older rules for ten minutes. Ordinary wild had 46 births and Working Shore V1 had 55. Only 23 and 24 parent–child pairs respectively could be compared at the same developmental stage, with equal pair count, in the same terrain band and free of a load. Of 30 original lines, one and two remained. The birth ledger keeps the lost lines.

[Three observed lives](Data/10.1/Fixtures/Family.csv) · [Admission counts and coverage](Data/10.1/Fixtures/Legacy.csv)

## Five rules in 48 matched seas

Each historical seed ran for 28,800 ticks under ordinary wild (3), original Working Shore (100), fixed neutral allocation (10101), a mutating marker with neutral mechanics (10102) and inherited functional allocation (101). The first four seas were the integrity pilot and remain in the first block once each. The second block ran unchanged. All 960 cumulative checkpoints passed the integrity checks. The two older rules reproduced their archived measurements, and the fixed and marker trajectories agreed physically on every tick. Marker and functional trajectories first diverged between ticks 3,701 and 4,581.

### A substantial loss of shared shade

The [paired estimates](Data/10.1/Field/Effects.csv) give each sea equal weight. A shared shade credit counts a qualifying use by an animal other than the mover. One visitor can qualify several times.

| Mean per sea unless marked | Original Working Shore | Functional allocation | Paired change and 95% interval |
| --- | ---: | ---: | ---: |
| Food absorbed by minute 10 | 10,640.72 | 8,889.88 | −1,750.84 [−2,428.24, −1,083.45] |
| Births by minute 10 | 72.04 | 58.23 | −13.81 [−19.31, −8.29] |
| Shared credits by minute 10 | 160.38 | 80.44 | −79.94 [−102.33, −57.65] |
| First shelter by minute 12 | 85.42% | 79.17% | −6.25 points [−26.14, +14.87] |
| Shared credits by minute 30 | 2,701.02 | 1,696.65 | −1,004.38 [−1,260.10, −745.27] |
| Births by minute 30 | 338.15 | 311.60 | −26.54 [−48.42, −5.02] |
| Food per 100 Lume-seconds by minute 30 | 85.55 | 83.53 | −2.02 [−3.38, −0.71] |
| Cost per 100 Lume-seconds by minute 30 | 57.81 | 56.26 | −1.55 [−2.79, −0.29] |
| At least one extinction by minute 30 | 10.42% | 14.58% | +4.17 points [−11.57, +18.88] |

The [preservation checks](Data/10.1/Field/Margins.csv) compare each outcome with a practical limit. For food, births and shared shade, the comparison is functional allocation minus 90% of the corresponding control. Harm means the entire paired interval for the margin lies below zero. A decline can be measurable while its size relative to the limit remains uncertain.

| Functional allocation versus | Cleared | Harm beyond the limit | Unresolved |
| --- | ---: | ---: | ---: |
| Original Working Shore, 71001–71024 | 1 | 3 | 11 |
| Original Working Shore, 71025–71048 | 1 | 2 | 12 |
| Original Working Shore, all 48 | 2 | 4 | 9 |
| Ordinary wild, all 48 | 2 | 2 | 11 |
| Fixed allocation, all 48 | 5 | 0 | 10 |
| Neutral marker, all 48 | 5 | 0 | 10 |

The four pooled failures against rule 100 were food and births at minute 10 and shared shade at minutes 10 and 30. The two cleared checks were sustained turning at minutes 10 and 30. Both shade failures repeated against ordinary wild. With the new mechanics and fixed allocation, shared credits averaged 1,868.21 at minute 30. This control also failed both shade limits in both blocks. The data cannot assign the whole decline to inheritance.

Six of 24 functional seas emptied in the first block, compared with four under rule 100 and two under ordinary wild. The repeat had one, one and two respectively. We retained all those histories. By minute 30 all seas under rules 100 and 101 had reached the original shelter milestone, even with the loss of shared shade. No arm recorded a tick meeting the earlier feeding-specialisation overlap screen.

### Which pair did the work?

Under rule 101, a pair behind the front carried the reed for 3,077,028 of 4,982,966 held ticks. Averaging within each sea first gives 62.9% of held ticks. With fixed allocation the mean was 61.7%. At the waterline the same free pair can contribute to both support and stroke. The displayed foot or paddle label describes the larger share. The support count counts pairs, and a free hand with no reading can be unbound.

Of 6,098,472 free-hand ticks with a reachable reed in the preceding pose, 165,730 ended in a grip. The [activity records](Data/10.1/Field/Activity.csv) include 4,922,812 held ticks without a push and 61,444 pushes of 2,876 distinct lights. A single reed can push several lights. There were **146 immediate holder gains and 2,485 losses**. Fourteen lights expired, two holders lacked a mouth reading and four events were censored. There were no unresolved contacts. In Sea 71027, 19 pushes of four lights produced no change in holder reach. The first shelter arrived at tick 28,272, only 33 simulated seconds before the end.

### The direction reversed

The birth check reproduced all 14,957 functional child allocations, including 350 reflected mutations. There were 14,055 third-generation or later births and 974 three-generation comparisons with matching terrain band, pair count and unladen maturity. Of the 1,440 original founder lines, 43 still had living members at the end. Later founding populations receive separate identities.

Even a neutral marker can become common when a family has more children. In a synthetic example the offspring-weighted shift was +0.5 under both assignments, giving a difference of zero. The [five-arm protocol](Data/10.1/Protocol.md) fixes the comparisons, observation windows and stopping rules. Within an era, minute of birth, pair count and habitat, we measured how much weighting each parent by its offspring through age 120 seconds shifted the mean inherited bias. We compared that shift with the marker in the same seed.

| Functional shift minus marker at minute 30 | Paired mean | 95% interval |
| --- | ---: | ---: |
| 71001–71024 | +0.01093 | [+0.00238, +0.02016] |
| 71025–71048 | −0.01266 | [−0.02247, −0.00346] |
| All 48 | −0.00086 | [−0.00822, +0.00629] |

The [directional check](Data/10.1/Field/Selection.csv) therefore failed to repeat. Of 13,621 functional nonfounders with complete 120-second follow-up, 10,559 were in groups with measurable variation. Those groups contributed 6,613 offspring. A repeated family resemblance demonstrates inheritance. These data do not establish selection for either end of the body.

**Decision.** Keep the body rules as a labelled experiment. Preserve the original Working Shore choice and the ordinary wild default. All five arms ran on previously studied seeds, and the intervals apply to individual measures. The mechanical trade-offs and verified transmissions do not overcome the ecological losses.

## Reproducing the comparisons

Run `./Tests/BodySelection/Run.ps1 -Verify` from the repository root with the [native tools](Build.md). The runner checks the five fixture tables, validates legacy hashes and recomputes the [10.0 field](WorkingShore.md) and [meal comparison](ReedOutcomes.md) summaries from their archives. Use `-Offline` alone for the synthetic and historical checks. To recompute this study’s estimates from stored records, run `./Tests/BodySelection/Run.ps1 -Phase Check`. None of these commands runs the full field study.

To generate the per-sea records with MSVC, PowerShell 7 and Node.js 24, run the following commands in order. The pilot covers 71001–71004. Development adds 71005–71024 and Repeat adds 71025–71048. Do not rebuild the executable between blocks. Each process runs one seed. Use `-Workers 1` on each block for serial execution.

```powershell
./Tests/BodySelection/Run.ps1 -Phase Build
./Tests/BodySelection/Run.ps1 -Phase Pilot
./Tests/BodySelection/Run.ps1 -Phase Development
./Tests/BodySelection/Run.ps1 -Phase Repeat -Verify
```

The [survey](../Tests/BodySelection/Survey.c) advances all five arms side by side. Each has its own state and active research counters, including energy spent on signals. The sampler counts a free hand once per tick if at least one unowned reed is reachable from its previous completed pose. A retained grip at the next tick counts as a pickup from that opportunity. Other actors, new reeds and turns can change the available shaft. `ready` and `picked` therefore use a different denominator from total grips. In the four Working Shore arms each retained reed-tick without a displacement counts once in `noPush`. Displacement fields are zero for ordinary wild.

The reader compares fixed and marker physics every tick, including all active animals, the tide state, lights, bodies’ pair bindings, hauls and meals. It checks the [older arms](Data/10.0/Field/Field.csv) at all four cumulative checkpoints. For a displaced light, it restores only that light on a disposable copy to test immediate reach at the same mouth. An effect on a checkpoint tick remains censored there. The [10.0 six-second study](ReedOutcomes.md) addresses a separate outcome.

The [per-sea rows](Data/10.1/Field/Field.csv) retain hashes and denominators. Read `tilt` as the sum of absolute angles in radians over loaded ticks. `load`, `slip` and `propulsion` are sums at the completed poses. The free pose is sampled on entry, maturity and surviving decisions. These pose fields apply to the three new arms. Energy costs already include grip, carrying and signalling. The underlying [first divergences](Data/10.1/Field/Divergence.csv) use zero for no difference observed. Comparing allocation across arms never assumes a matching serial identifies the same individual after divergence.

The [birth summaries](Data/10.1/Field/Births.csv) record the number of same-stage matches and eligible lives at each checkpoint. The signed shift applies only to marker and functional allocation. Read it only where `shiftValid` is one. The [analysis](../Tests/BodySelection/Study.cjs) uses equal weight per sea and reports individual paired intervals. Raw birth and field records stay under `Saved/Shore101F`. To reconstruct the tables from those records, run `./Tests/BodySelection/Run.ps1 -Phase Report -Verify`.
