# The Way Back

**Perry travelled 444.85 units to use the same frond again.** In the Second Nature version of Sea 71028, Perry #89 received shade from frond #5 at tick 8,290. The next qualifying use came 19.88 seconds later. The frond had stayed in a group of four. Soon afterwards, for 67.75 seconds, no Lume came within 72 units of any of their centres.

![Perry’s route in Second Nature Sea 71028. The path leaves frond 5, passes the 72 and 150 unit boundaries and loops back to the same placement. Two empty intervals last 15.25 and 67.75 seconds.](Data/9.2/Landmarks/Perry.svg)

**A read-only route map is worth pursuing. Keep the 9.0 learner.** The replay can distinguish a long trip, a short excursion and an interval when even passing traffic stopped. Whether a Lume remembered the way is a separate question. On matched courses, giving the native learner a fading estimate of a useful location produced no dependable improvement in finding it again or leaving when it was gone.

[Every position on Perry’s trip](Data/9.2/Landmarks/Paths.csv) · [Fronds and links](Data/9.2/Landmarks/Pieces.csv) · [Credited visits](Data/9.2/Landmarks/Guests.csv) · [Presence intervals](Data/9.2/Landmarks/Intervals.csv)

## What the map measures

The line connects the body centre at each completed tick, including contact pushes. Its length is the sum of the steps. Distance **from the shelter** uses the nearest member centre at that tick. Perry got 173.11 units away at the farthest point. There are 319 positions and 318 steps. The frond strokes show axes at the recorded positions, angles and lengths. The contour lines interpolate the [native height grid](Data/9.2/Landmarks/Heights.csv) with a fixed water level of 120. Only the four selected fronds and Perry’s path are drawn. The presence strip counts **all living animals**, regardless of who earned shade.

- A guest qualifies when a placement by another Lume from the same era has saved the guest 0.056 incremental energy under the [native rule](../LumenCore/Core/materials.h). This can happen after arrival. A stationary episode needs at least three connected unheld fronds with unchanged membership, links, positions, angles, origin ticks and placement revisions across the visit tick.
- The historical return test requires another qualifying visit in the same episode more than six seconds later, with at least one intervening tick beyond **72 units from every centre**. Returns can involve different pieces in that group.
- The stronger departure test uses **over 150 units from every centre**. The hand senses up to 92 units from the nearest point on a frond. The hand offset was under 26 and half-length at most 27.01 in the traces. The larger boundary guarantees the fronds are out of hand range. A shorter distance can also be out of range. Terrain, trails and other cues may still be present.

### Two historical checks and two Second Nature examples

The 8.x examples use ordinary wild rules, reproduced by 9.0 on the same seeds. The two Second Nature runs are separate histories. For each, the [native observer](../Tests/Landmarks/Map.c) used the [existing episode detector](../Tests/Homes/Homes.c) and matched the [9.0 field archive](Data/9.0/Field/Field.csv) at 2, 10, 12 and 30 minutes, including all applicable hashes. The times below are ticks at 16 Hz. A dash means the route never cleared 150 units.

| Rules and sea | Guest | Frond | Use | Beyond 72 | Beyond 150 | Reuse | Path length | Farthest |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ordinary 71003 | Finn #105 | 27 | 10,132 | 10,238 | — | 10,638 | 381.80 | 105.86 |
| Ordinary 71003 | Finn #105 | 8 | 10,375 | 10,538 | — | 11,899 | 1,297.07 | 118.34 |
| Ordinary 71028 | Nia #232 | 78 | 18,681 | 18,723 | 18,784 | 19,433 | 991.25 | 260.86 |
| Ordinary 71028 | Nia #232 | 78 | 19,433 | 19,451 | 19,513 | 20,083 | 848.12 | 213.55 |
| Second Nature 71003 | Gaia #96 | 154 | 8,799 | 8,831 | 8,905 | 9,183 | 866.88 | 305.01 |
| Second Nature 71028 | Perry #89 | 5 | 8,290 | 8,322 | 8,394 | 8,608 | 444.85 | 173.11 |

Finn’s two journeys overlap. Summing their lengths would count some steps twice. In [the four replays](Data/9.2/Landmarks/Survey.csv) the two departure rules counted 86 and 28 returns in ordinary 71003, 49 and 16 in ordinary 71028, 82 and 26 in Second Nature 71003 and 28 and 12 in Second Nature 71028. These are selected seas and repeated visits. They cannot estimate an effect of social memory.

**Other places can be pinned by location.** In Second Nature 71003, Cyra #17 gained food near (1405.77, 831.67) at tick 358 and again within 48 units at 1,111. Yara #45 switched from swimming to walking near (411.77, 350.20) at tick 4,452 and again nearby at 4,746. Each went over 300 units away between events. These examples use the body position when gathered food increased or walking began. They establish neither reuse of the same food item nor a permanent crossing. [Trips](Data/9.2/Landmarks/Trips.csv) gives anchors and exact departures. Outside Perry’s return, the path file samples once per second plus endpoints, departures and maximum distance. The length column always includes every tick.

## A read-only map in the observer

The most useful view would let a player pick a linked shelter, a meal or a crossing on the paused map, then trace one visitor. Show the outward path, the first departure, the farthest point and any verified return. Put **presence** and **benefit** on separate lines. At tick 9,720 someone was near Perry’s shelter again. No further guest use qualified before that episode ended at 9,768. End a structure’s line on movement, replacement, a change of links or a new founding era. Keep a location pin distinct from a physical structure.

The [native readback test](../Tests/Landmarks/Readback.h) starts with a copy at tick 8,160. Using only the public picture and material records it follows the selected members #5, #62, #73 and #129. The earlier guest list requires an earlier checkpoint. Perry’s frond #5 was born at tick 4,053 and placed by #52 at 6,254, revision 2. Its centre is (1564.94, 417.93). [Fifteen cursor checks](Data/9.2/Landmarks/Cursors.csv) compare the copy with forward history. At 8,607 the return is absent. At 8,608 it appears. At 9,600 only 965 consecutive empty ticks are visible. At 9,719 the count reaches 1,084. The full contexts agree byte for byte at 9,768. One more step on the copy ends the episode and leaves the source hashes unchanged.

### Using Places

Press **F7** while watching an ordinary wild or Second Nature sea, live or in rewind. **Q**, **W** and **E** choose shelters, feeding places and crossings. Click a row or use **Up** and **Down** to select a place. **Left** and **Right** change the visit. **Esc** or **F7** closes the map and restores the prior pause state. In the Atlas, F7 keeps its original family shortcut.

![Places in Second Nature Sea 71028 at tick 9,720. Perry returned at 8,608. A Lume is nearby again after an empty interval of 67.75 seconds.](Data/9.2/Landmarks/Places.png)

To see this example, start a fresh sea with `-LumeSocial -LumeSeed=71028 -LumeSkipIntro`. Let it reach about 10 minutes and 8 seconds of simulated time, then open **F7** and choose the row with frond #5 and a return at tick 8,608. The captured view was paused at exactly 9,720. There was a Lume nearby again on that tick, even though the last mark in the strip can be narrower than a pixel.

The [map](../Source/Lumenlife/PlaceSheet.inl) shows the visit and the outward path in gold, then the path after the farthest point in mint. The pale dashed edge is 72 units from the nearest member centre or the location pin. The path ends at the same visitor’s next use, the last living position, a change to the structure or the viewed tick, whichever comes first. The strip continues for the observed lifetime of that place from the selected visit. Mint marks ticks when at least one Lume was nearby. The longest uninterrupted gap is given separately.

The [reader](../Source/Lumenlife/PlaceRoutes.h) uses the [five-minute rewind](../Source/Lumenlife/LumeClock.h) and one scratch copy. It checks the run, seed, rules, era and cursor, then verifies world, tide and social hashes before showing results. A query may cover less time when viewing the past or a new founding era. The first sample establishes continuity. Only visits with an observed preceding tick and a living position are shown. Food and crossing pins stay at the first recorded position, grouping later events of the same kind within 48 units of the nearest pin. The list is rebuilt each time, so extending or shortening the interval can change the pins.

Positions are temporary and indexed by serial ID. The native 9.0 fixture at tick 9,720 used 1,359,752 bytes of position buffers for 138,453 positions and 2,830,716 bytes for the copied world, excluding picture, indices and other overhead. All steps count toward path length. Long lines on screen use a subset of positions plus the endpoints, departures and farthest point. The clock reads in short batches on one thread. Closing discards the query. No material, food, world rule or animal memory is changed.

## Does a local memory help?

The [course](../Tests/Landmarks/Arena.c) starts from all 30 founder bodies in each of the 48 previously studied seeds 71001–71048. Each founder tries food and cover separately. These are controlled exercises, distinct from the freely running seas above. No independent confirmation sample was used.

The [one-place trace](../Tests/Landmarks/Trace.h) starts at the animal’s position after gaining food or saving over 0.005 energy from shade on a tick. Each new qualifying contact replaces it. It stores a body-relative vector, integrated travel, strength of the latest benefit and elapsed ticks. Velocity and yaw changes update the vector. The estimate fades with age and travel and expires at 48 seconds. There is no world coordinate, distant food reading, prescribed turn or return bonus in the input.

On a one-animal copy the four unused social readout columns receive strength, signed forward and lateral projections and capped range. They begin at zero and use the [existing actor and critic updates](../LumenCore/Core/brain.h). No contact with another animal occurs. The original 32 senses, recurrent learner, exploration, hand, emitted light, trails, terrain and energy costs operate on the course. These signed measurements are laboratory inputs only. Both field ecologies retain their existing policies.

Each exercise starts at (900, 585), age 36 seconds and energy 60. Four 18-second practice rounds rotate the starting heading in quarter turns. Only learned weights and the exploration stream carry over. Food practice starts with a solitary light and offers another after three seconds. The cover exercise uses three linked fronds with grip disabled. The animals choose their own movements. There are no births, other food sources, neighbours or rain. The course uses the founder’s wild body and a deterministic exploration stream derived from that seed and ID.

In the test, wait up to 18 seconds for a decision more than six seconds since the last useful contact and beyond the animal’s food vision or 180 units from both possible cover centres. The outer fronds are 30 units off centre. **731 of 1,440 food starts and 793 of 1,440 shelter starts departed.** The others remain in the start counts and in the per-start comparisons. They did not produce a matched search.

At departure copy the same body, learned weights, recent states, trails and random stream. On copies only, replenish the light once or leave the patch empty. Keep the shelter, move it 210 units to one side or remove it. Compare the intact trace, clearing it once, reversing its bearing by 180°, removing the calibration biases and quadrupling them. All can learn from subsequent local contact. The native test requires the same 32 senses, hand inputs, position, orientation, velocity, energy and random state at the first choice. The later trajectories can diverge. In total there were 19,205 matched follow-up runs of 24 seconds each.

### Return and benefit

Each cell gives counts in the order **intact / cleared / rotated**. Reaching the old location means coming within 48 units of its centre. Benefit means eating the light or saving at least 0.056 energy from physical shade over the follow-up. The latter can occur off centre. It uses the actual shaded movement debit and cover fraction, without a simulated maker or a placement claim.

| Destination | Departures | Reached old location | Benefited | Re-entered old location |
| --- | ---: | ---: | ---: | ---: |
| Replenished patch | 731 | 47 / 49 / 47 | 21 / 20 / 20 | 1 / 0 / 0 |
| Depleted patch | 731 | 51 / 58 / 55 | 0 / 0 / 0 | 1 / 2 / 2 |
| Stationary shelter | 793 | 88 / 89 / 86 | 89 / 87 / 87 | 8 / 9 / 8 |
| Moved shelter | 793 | 80 / 79 / 79 | 37 / 36 / 36 | 10 / 9 / 9 |
| Removed shelter | 793 | 80 / 81 / 81 | 0 / 0 / 0 | 9 / 8 / 8 |

Re-entry requires going outside 72 and returning inside 48 more than six seconds after the first entry. For moved cover, benefit is measured at the new site. The [paired outcomes](Data/9.2/Landmarks/Overlap.csv) show why a single successful trip is weak evidence. Of 88 returns to stationary cover with the trace intact, **87 also occurred after clearing it**. Holding the learned policy and route history fixed leaves most of the behaviour intact. Removing the cue changed the first turn sign in 13 food and one cover departure.

The estimated gain over clearing in useful returns was **+0.30 percentage points** [−0.91, +1.54] for food, **+0.28** [−0.18, +0.80] for stationary shade and **+0.07** [−0.35, +0.47] for moved shade. Food changed by +1.07 points in the first 24 seeds and −0.47 in the next 24. Efficiency divides the shortest distance to the old 48-unit circle at departure by path length to entry, scoring zero for a miss. The change was −0.00061 [−0.00330, +0.00176] for replenished food and −0.00018 [−0.00191, +0.00116] for standing cover. Standing-cover efficiency gained 0.00155 against rotation, with a lower bound barely above zero. The advantage did not hold against clearing.

**Drift was measurable.** The ordinary estimate overreads forward speed by 3% and yaw by ±0.0015 radians per tick, with sign balanced by seed and ID. At departure the mean error from the last useful position was 26.23 units for food and 20.98 for cover. Under fourfold bias it reached 104.86 and 84.25. Without bias it was under 0.001 for both. Those three conditions yielded 21, 21 and 20 meals respectively and 89 shade successes each at standing cover. Better position estimates alone did not produce better search.

[Courses and starts](Data/9.2/Landmarks/Courses.csv) · [Per-seed results](Data/9.2/Landmarks/BySeed.csv) · [Paired differences](Data/9.2/Landmarks/Differences.csv) · [Position errors](Data/9.2/Landmarks/Odometry.csv) · [Examples in both directions](Data/9.2/Landmarks/Examples.csv)

### What happened after a miss?

A separate follow-up started at the first decision within 48 units of an empty patch or a removed shelter on the intact path. Of the 51 and 80 entries, 48 and 78 included such a decision. Copy that exact moment and compare keeping, clearing or reversing the trace over another 48 seconds, through its expiry.

| Former destination | Matched visits | Left beyond 150 | Returned inside 48 after leaving | Alive and beyond 150 for the last six seconds |
| --- | ---: | ---: | ---: | ---: |
| Depleted patch | 48 | 48 / 48 / 48 | 12 / 13 / 12 | 35 / 36 / 35 |
| Removed shelter | 78 | 76 / 76 / 76 | 29 / 29 / 29 | 50 / 50 / 49 |

Two animals never cleared the old shelter by 150 units under any condition, founder #4 from 71003 and #26 from 71027. There was no advantage over clearing in successful abandonment. Staying nearby can occur even when the cue is absent. These are selected visits with no competing resource to seek. They do not show whether a Lume inferred that a site had changed.

[All 378 follow-ups](Data/9.2/Landmarks/Misses.csv) · [Totals](Data/9.2/Landmarks/AfterMiss.csv) · [Paired comparisons](Data/9.2/Landmarks/MissDifferences.csv)

## Reproduce and audit

Use PowerShell 7, MSVC with a Windows SDK and Node.js 24 from the project root. The measurement build used MSVC 14.44.35207, strict floating point and SDK 10.0.26100.0. One process steps one context at a time.

```powershell
./Tests/Landmarks/Run.ps1 -Check
./Tests/Landmarks/Run.ps1 -Study Places
node Tests/Landmarks/Route.cjs
```

The [runner](../Tests/Landmarks/Run.ps1) writes full local results under `Saved/Landmarks`. Add `-Study Map`, `-Study Arena` or `-Study Places` to run one part or `-ReportOnly` to reanalyse existing output. `-Check` compares all summaries and the figure with the archive. The standalone [figure check](../Tests/Landmarks/Route.cjs) needs only Node and the archived measurements. The [native Places tests](../Tests/Landmarks/Places.cpp) exercise real and synthetic visits. With a compiled editor, `./Scripts/VerifyPlaces.ps1 -Editor` checks the input paths, captures the map and rejects any world save.

The Unreal 5.8 editor [Places check](../Scripts/VerifyPlaces.ps1) passed ten views at each of 1280 × 720, 1920 × 1080 and 2560 × 1080. It cancelled a read, blocked live controls, checked the tick before Perry returned, revisited the original ordinary histories, opened Learn and restored the live view. In Second Nature Sea 709 at tick 9,600 the final world, tide and memory hashes were `2582052840`, `2560111041` and `1353585997`. Each run used its own empty user directory. No run wrote a world save.

- [Field analysis](../Tests/Landmarks/Map.cjs) follows each completed tick of four 30-minute histories. `social=0` denotes ordinary wild. `episode` is local to the history. In the trips file `away` and `out` are first crossings of 72 and 150 units, or 300 for the stronger location test. Zero means no recorded crossing. A quiet row ends at the last observed position in its interval. The survey’s quiet columns identify selected examples in the social runs only.
- [Course analysis](../Tests/Landmarks/Arena.cjs) reports raw counts and means across seeds. For rates and intervals, average within seed first. Resample whole paired seeds 10,000 times with replacement and take sorted draws 250 and 9,750. The follow-up uses the 26 food and 37 cover seeds with eligible decisions. Intervals are exploratory, with no adjustment for multiple outcomes. Sparse events and zero observed differences do not establish equivalence.
- The raw course codes are 0–4 in table order. Trace conditions are 0 intact, 1 cleared, 2 rotated, 3 without bias and 4 with fourfold bias. `first` and `fork` are elapsed ticks, with zero for no event. `lateSeconds` measures time inside 72 during the final eight seconds. `loopSeconds` counts ticks inside 150 at or after 96 consecutive ticks of same-sign turn controls over 0.7 in magnitude, divided by 16. `awayPct` requires the last six seconds outside 150. `changed` and `sign` compare the first turn with the cleared copy.
