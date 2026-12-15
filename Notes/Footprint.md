# Where the shade went

In ordinary Sea 71014, **#280 carried reed 91 from site 3 to site 4 while #312 travelled the other way**. At release, the new position covered an estimated 964 extra square units at site 4 at a cost of 136 at site 3. #312 never received its strongest shade from 91 during the journey.

By tick 28800 the two places had changed in different ways. Since enrolment, usable shade grew by **2,072** square units at site 4 and shrank by **3,780** at site 3. Loose reeds already cast considerable shade. Even successful additions could overlap existing cover or leave exposed ground behind.

These are selected ordinary wild histories. The [measurement protocol](Data/10.6/Footprint/Protocol.md) fixed the sites, samples and comparisons before the new observations. The visits and rejoin were known. The two sites in 71014 are the [9.6 pair midpoints](Data/9.6/Continuity/Opportunity.csv). Site 2 in ordinary 71012 is the earlier first-use location. Each disk stays fixed at radius 96, including before it qualified for study. Each comparison uses the same terrain, supply and weather at that instant.

## From loose stock

![Equal-scale maps of shade from loose stock, at enrolment and at tick 28800. Site 4 grew after enrolment, sites 3 and 2 contracted.](Data/10.6/Footprint/Maps.svg)

One cell represents four square world units. A cell counts when its centre gets at least a 10% movement-cost discount from the strongest available reed. Green marks cells where a standing group alone clears that threshold. Such a group has at least three connected reeds, none held, with at least one recorded placement. Gold marks all remaining qualifying shade. The [mapped cells](Data/10.6/Footprint/Strips.csv) use native axes and include shade cast into a disk from outside.

| Sea and site | Loose area (local reeds) | Enrolment | End | Covered at both endpoints | Gained | Lost |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 71014 · 4 | 21,756 (13) | 21,500 | 23,572 | 19,588 | 3,984 | 1,912 |
| 71014 · 3 | 14,124 (8) | 21,384 | 17,604 | 16,492 | 1,112 | 4,892 |
| 71012 · 2 | 11,332 (7) | 14,284 | 7,876 | 5,604 | 2,272 | 8,680 |

The last three columns compare enrolment with tick 28800. A cell can lose shade and regain it in between. The first loose pools appeared at 3887 in 71014 and 3953 in 71012. In 71014, the second era began at 7051 with inherited material. Site 4 already had 19,580 units of shade, including 3,428 from standing groups. Site 3 had 12,840, all outside such groups. The later visit at 10969 to reed 29 in site 4 belongs to a placement at 5543 in the previous era.

### What remained

Follow the [individual reeds](Data/10.6/Footprint/Stock.csv) by slot and birth. The table starts with centres inside each disk at enrolment. Each column through unchanged pose narrows the preceding count. A small movement can leave the recorded revision unchanged.

| Site | Enrolled | Same instance anywhere at end | Still local | Same revision | Unchanged pose | Other local arrivals at end |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 4 | 11 | 11 | 9 | 7 | 2 | 5 |
| 3 | 15 | 15 | 10 | 3 | 0 | 1 |
| 2 | 8 | 7 | 4 | 0 | 0 | 0 |

At site 4 the local count rose to 14, including 12 standing members. Standing cover grew from 18,788 to 20,172. The longest covered span across the east–west diameter grew from 141 to 174 units, closing a 17-unit internal gap. At site 3 the local count fell to 11, with eight standing members. Standing cover dropped from 21,384 to 12,784 even as the longest diameter span **grew** from 99 to 125. One transect misses losses elsewhere.

At site 2 reed 173 wore out and its slot was replaced elsewhere at 27909. Three more original reeds, including 130, ended outside. At 21600 no standing group reached the disk at all. By the end there were four local reeds and 1,492 units of standing cover entering from outside. The longest covered span had fallen from 110 to 26.

### Wear, joints and stronger shelter

The [native calculation](../LumenCore/Core/materials.h) uses distance to a finite shaft. Width and joint count increase shade radius. Wetness and joints raise the peak discount, and wear reduces it. Held reeds give no shade. A reed centre over 72 units away is excluded. Overlap matters because only the largest discount applies.

| Site | Mean local wear, enrolment → end | End area at 20% | End area without joint bonus | End area without wear | End area from never-placed reeds alone |
| --- | ---: | ---: | ---: | ---: | ---: |
| 4 | 0.394 → 0.533 | 16,128 | 19,612 | 25,608 | 5,256 |
| 3 | 0.322 → 0.476 | 10,648 | 15,708 | 19,700 | 460 |
| 2 | 0.166 → 0.624 | 3,444 | 7,012 | 9,252 | 0 |

Each column changes one condition on the same end sample. Removing just the joint bonus at site 4 costs 3,960 units. At site 3, even erasing all wear leaves 1,684 fewer units than the observed enrolment area. Changing the stock, positions, moisture and connections also matters. Never-placed reeds can have links or prior grips. These comparisons preserve observed moisture and cannot partition the whole history into additive causes.

## First useful moves

At each local placement, compare the completed shade map with a copy returning that reed to its pickup pose and removing the new joints at both ends. Preserve any actual wear reduction, all other movement and any broken links. A positive addition gains more cells than it loses. Separately count a [guest](Data/10.6/Footprint/Guests.csv) when someone other than the mover crosses the native 0.056 incremental credit threshold on that exact placement before another grip. Both the visitor and reed must be local at qualification.

| Site | Local placements | Positive | Positive with guest | First positive tick | Earliest positive placement later used | First such guest |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| 4 | 36 | 31 | 16 | 7248 | #114 moved 84 at 9512, +48 | #167 at 13307 |
| 3 | 55 | 41 | 16 | 7818 | #120 moved 86 at 9031, +340 | #127 at 10323 |
| 2 | 43 | 28 | 6 | 4422 | #53 moved 165 at 7232, +232 | #61 at 7245 |

Counts start with material in the selected era. From enrolment onward the corresponding placement, positive and used-positive counts were 12/8/4, 15/12/5 and 29/17/4. All 34 remaining placements in the full sample reduced area. Ten still had a qualifying guest. At site 2, #98 moved reed 84 at 11931, gaining 828 units and losing 2,712. Guest #95 qualified there at 13661. A net loss can leave a useful patch.

### A broken connection and a later rejoin

At 11995 the 45–130 link broke in 71012. Shade fell from 10,332 to 9,672. At 12508, #109 joined 154 to 45 and 132. At 12687, #98 rejoined 130 to 45. The observed change over that last step was 12,068 to 13,764. The [matched comparisons](Data/10.6/Footprint/Additions.csv) all use the completed tick instead.

| At 12687 | Area | Loss against observed |
| --- | ---: | ---: |
| Actual | 13,764 | 0 |
| Suppress 130's shade alone | 12,720 | 1,044 |
| Remove the new joint on both ends | 12,960 | 804 |
| Both omissions | 12,088 | 1,676 |
| Return 130 to pickup pose without the new joint | 12,088 | 1,676 |

The two separate omissions overlap. Adding their losses would overstate the joint result by 172. Guest #124 qualified at 13216 with 0.069936 credit. The [independent path test](Service.md) found insufficient evidence of a qualifying lost visit before the rejoin. The extra area and later benefit alone cannot demonstrate restoration.

## The journey and the transfer

The [254 movement samples](Data/10.6/Footprint/Journey.csv) follow #312, born at 21331, from qualification on 182 in site 4 at 22017 to qualification on 176 in site 3 at 22270. The last completed position inside 4 was at 22151 and the first inside 3 at 22198. The intervening qualification on 22 at 22184 was outside both. Reeds 182 and 176 had been gripped again after their placements, so those endpoint credits count in the [route record](../Tests/Districts/README.md) but fail the earlier before-next-grip test.

| Sample ticks | Shade at the actual cost point | Steps | Distance |
| --- | --- | ---: | ---: |
| 22017–22084 | At least 10% | 68 | 49.07 |
| 22085–22172 | Below 10%, including 50 steps with zero shade | 88 | 62.19 |
| 22173–22270 | At least 10% | 98 | 63.62 |

Distance sums each step from its starting point through completed movement, including separation and the first step. Shade is sampled before separation. Across 174.88 units #312 held nothing, saved 2.05602 in gross movement cost and received 0.40905 in marginal placement credit. The gap began inside site 4. Shade cleared the threshold again before #312 reached site 3.

**Exploratory follow-up.** After seeing #280's carry, check every [placement crossing between these disks](Data/10.6/Footprint/Transfers.csv) in the saved frames. Compare both disks at the release tick with the same pickup-pose alternative used above. The disks are disjoint, so their simultaneous area differences can be added.

| Mover and reed | Held from → release | Sites | Source change | Destination change | Combined | One-unit grid |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| #92 · 1 | 9672 → 10122 | 4 → 3, before enrolment | 0 | +1,488 | +1,488 | +1,487 |
| #280 · 91 | 21981 → 22095 | 3 → 4 | −136 | +964 | +828 | +827 |
| #325 · 180 | 23807 → 23879 | 3 → 4 | −104 | +320 | +216 | +219 |

At 22017 #280 still held 91, which was linked to 115. By release it had no links. The comparison leaves that break in place. At 28800 both 91 and 180 were still in site 4 under later revisions. None of the three transfers had a local qualifying guest on the transferred revision before another grip. A physical transfer is observable here. Its purpose, cost recovery and effect on later traffic remain unresolved.

### Shelter alongside food

On the same snapshots, a reference body of radius 11 can reach a single light at distance strictly below 18. The [maps](Data/10.6/Footprint/Cover.csv) keep each opportunity separate and also test both together.

| Site and tick | Shade | Light reach | Both | Either |
| --- | ---: | ---: | ---: | ---: |
| 4 at 22017 | 21,084 | 1,016 | 148 | 21,952 |
| 3 at 22017 | 18,356 | 3,484 | 3,248 | 18,592 |
| 3 at 22270 | 18,016 | 2,208 | 1,528 | 18,696 |
| 2 at 12687 | 13,764 | 0 | 0 | 13,764 |

The sites differ in ambient food opportunity. These areas do not measure a meal, an added food service or dependence between places. No current or footing effect was introduced.

## What could be picked up

The [access counts](Data/10.6/Footprint/Access.csv) use actual unladen animals inside each disk at pickup time. A loose reed has its centre inside, no holder and no links. An ungathered one also has no previous grip on that instance. The actual hand must reach the shaft, with pressure above 0.15 for a pickup. Each animal can contribute many samples.

| From enrolment | Unladen samples | Loose within reach | Positive pressure | No ungathered stock | Present but distant | Reachable ungathered | Actual pickups, any target |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 4 | 3,861 | 181 | 310 | 310 | 0 | 0 | 23 |
| 3 | 6,848 | 225 | 495 | 495 | 0 | 0 | 45 |
| 2 | 10,554 | 777 | 2,195 | 2,144 | 50 | 1 | 69 |

The three ungathered-stock columns partition positive-pressure samples. Previously handled material remained available. The [pickup ledger](Data/10.6/Footprint/Pickups.csv) follows animals starting inside, including targets outside the disk. At sites 4, 3 and 2 respectively, 16, 25 and 35 of these later pulls ended without a new placement, 2, 7 and 8 placed outside and 5, 13 and 26 placed inside. None remained held at cutoff. Placements also arrive from outside, which explains the differing denominators.

The scarcity screen triggered before and after enrolment at every site. On a frozen copy, move each still-loose ungathered replacement back to the [retirement centre](Data/10.6/Footprint/Returns.csv) of its predecessor, keeping its current shape, orientation and condition. This preserves total stock. Neither 71014 site had an applicable replacement on a positive-pressure sample. At site 2 after enrolment 73 samples were exposed, eight gained reach and one lost it. The actual single reachable fresh pickup was reed 6 at 23960. Its placement at 23984 gained 988 net units with no qualifying guest before regrip. The sensitivity test changes where a hand could reach. It cannot predict the next target or a later visit.

## Reproduction and limits

The [reader](../Tests/Footprint/Capture.c) observes private source copies. It leaves the ordinary learner, supply and material rules intact. One instrumented history and one clean history per seed ran from tick 0 through 28800. Both [endpoints](Data/10.6/Footprint/Seas.csv) matched 9.6 world and tide hashes and all 2,833,280 native context bytes matched their clean counterparts.

The [geometry reader](../Tests/Footprint/Geometry.c) samples every 160 ticks plus named events. The one-unit check on the selected snapshots differed by at most 56 square units from the primary grid. This does not bound error on other placements. Small differences can depend on the grid. Instantaneous copies do not replay a different future. Sites, individuals and steps in a sea are dependent.

In the cover table, `fineArea=-1` marks unsampled ticks, `integral` weights each cell by its strongest discount and `largest` measures a four-neighbour patch. The one-unit diameter counts only internal gaps. In the placement table, `mute` suppresses the focal reed, `cut` removes new joints, `both` combines these omissions and `lift` returns the reed to its pickup pose after the cut. The stock table also keeps outlying enrolment slots at the end. Filter on `inside` for local counts.

From the project root with Node.js 24, run the archive check without a simulation. It also checks the figure against the archived strips. The optional second command regenerates the figure.

```powershell
node Tests/Footprint/Check.cjs
node Tests/Footprint/Maps.cjs
```

With MSVC x64 and a Windows SDK, the [driver](../Tests/Footprint/Run.ps1) builds isolated fixtures. Only `Replay` advances worlds. It runs four histories sequentially. `Analyse` reuses the resulting same-build frames. Both verification commands compare every numeric table with the archive.

```powershell
./Tests/Footprint/Run.ps1 -Phase Fixtures
./Tests/Footprint/Run.ps1 -Phase Replay -Tag Rebuild -Verify
./Tests/Footprint/Run.ps1 -Phase Analyse -Tag Rebuild -Verify
```
