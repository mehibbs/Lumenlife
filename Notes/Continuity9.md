# The First Neighbours

**Can a place outlive the Lumes that changed it?** Yes, in several different senses. We saw a guest become a mover, a child use a structure after an empty interval and different fronds occupy the same patch. We found **no settlement candidate** under the full screen below. The most promising examples lack comparable natural controls. Local activity did not reliably increase when we tested the shade alone.

**Decision.** Keep the simulation and camera rules. Ordinary wild remains the default. The evidence supports showing a place's history alongside [individual journeys](Homes.md). It does not support a settlement badge, a new repair incentive, stronger joints or an occupation assigned to a Lume.

## Follow the place in your sea

Press **F7**, choose **Q** for shelters and select a visit. Press **R** or click **Place history**. The route follows an unchanged shelter. History fixes a circle at the visited frond's centre and keeps reading the same location after the shelter changes. **Left** and **Right** page through events. **Up** and **Down** switch shelter rows. **R** restores the route and its visit. **Esc** or **F7** closes Places.

* **Read the strip.** Mint means at least one living centre within 96 units of the chosen point. Gold marks your chosen visit. The list includes intervals over six seconds with no Lume inside. These can run up to the paused tick. The route uses a different boundary, 72 units from any member centre. The research disks below can have different centres again.
* **Compare the pieces.** A shade row uses the [Places visit rule](Landmarks.md#using-places) and locates the credited frond. The visitor can be just outside the circle. A return shows when this guest first went beyond 72 units from every member of that unchanged group. A later group can contain every original piece and still be a different episode. Pieces match by number and birth tick. Movement, holding, links or a new revision can end the episode. Different material at the same point carries its own mover.
* **Read a repair cautiously.** The record identifies who released the frond, including releases at death. A repair label requires a single new repair that tick, both ends fixed then, a surviving reciprocal link and a unique placing end. Ambiguous cases keep their placement rows. The death rows use the actual position at death for movers and guests in this record. Nobody is assigned a motive.

For Finn's example, open ordinary Sea 71003 at tick 13,894. In Shelters find his visit to #27 at 10,132 and open the history. Page forward to the three events at 12,585, then to #148's visit. Rewind to 12,584 and the final placement, repair and death will be absent. Places uses only the available rewind interval, up to five minutes in the current era. The first sample cannot establish a standing visit.

In Second Nature Sea 71012 at tick 21,946, choose #214's visit to #95 at 19,553. The fixed circle at that piece was empty for 2,067 ticks. The research circle midway between the two shelters was empty for 2,122. Both checks include every living position. Moving the centre changes which passers-by count.

## The guest carrying a frond

In ordinary Sea 71003, Finn #105 qualified at Xyla's frond #27 at tick 10,132, went beyond every member centre at 10,238 and qualified again at 10,638. He also came back to Oz's #8. [Finn and Echo](Neighbours.md) later exchanged energy in two ways at tick 11,611. We reproduced all four archived encounters during the overlap.

**Finn was already carrying #118.** He held it from tick 9,410 to 12,584. At 12,585, the tick he died, #118 joined #115. The four-piece shelter became a five-piece structure. All three old links survived. The new link counted as a repair because a previously broken piece joined another. The recorded grip and hauling effort was 7.328 energy. The native rule releases material on death. This is weak evidence of a decision to repair.

At tick **13,894**, guest #148, born after Finn died, crossed the shade threshold on his placement. The guest came from founding line 6 and Finn from line 24. [At tick 15,609](Data/9.6/Continuity/Use.csv), #178 returned to the same placement.

We copied each of the 14 ticks of #148's qualifying exposure independently. In each copy we restored the wear that #115 and #118 would have retained without that repair, allowing for weather since. The bodies took the same step with the same random state. Summing the observed incremental credits for #118 gives **0.05894**. Summing the matched one-step credits for #118 gives **0.05225**, below the 0.056 threshold. On the first altered tick #8 won instead. These are immediate credits on the observed path. A continuous alternative history could change the route and the eventual visit.

[Single ticks](Data/9.6/Continuity/Handoff.csv) · [Repair records](Data/9.6/Continuity/Repairs.csv) · [Original and changed pieces](Data/9.6/Continuity/Pieces.csv) · [Native check](../Tests/Continuity9/Example.c)

## What survived a gap?

* **An empty location.** In Second Nature Sea 71012, #214 left the study disk after 19,591. From 19,592 through 21,713 no living centre was inside, **132.625 seconds**. The same seven-piece structure stood through that entire interval. #214 had a child elsewhere at 20,596 and died at 21,482. #242 entered first at 21,714. The child, #234, entered at 21,852 and qualified on #65 at 21,946. A shift of #91 had ended the original episode by then. All seven physical pieces and six links survived. A gap in local presence can coexist with continuous cover. [Presence intervals](Data/9.6/Continuity/Presence.csv) · [Vacancies](Data/9.6/Continuity/Vacancy.csv)
* **A different structure.** The four-piece camera group in Second Nature Sea 71013 ended at 7,111. Its original makers had all died by 8,833. At 24,422, #252 used #82 placed by #284 in a three-piece group centred just 9.75 units away. No material was shared with the original group. There were four such locations across the camera and first repeated-use samples. Several visits to one replacement can qualify. This records spatial succession. Even near-identical coordinates can be coincidental. [Replacement visits](Data/9.6/Continuity/Replacements.csv)
* **A new population.** Second Nature Sea 71009 was empty from 6,273 until founders entered at 6,321. The camera at 7,417 counted #42's work from the previous era. Excluding earlier placements and users and clipping join ages to the new population leaves two movers instead of three, and 1,096 ticks instead of 3,383. The trigger tick stays the same. This exact group had stood for only 18 ticks. In ordinary 71014 the restricted predicate first passes at **10,195** instead of **9,338**, on another piece. In social 71035 and 71043 it moves from 15,915 to 16,435 and from 14,274 to 14,594. We retained the original triggers. [Camera comparison](Data/9.6/Continuity/Camera.csv) · [Contributing pieces](Data/9.6/Continuity/AfterRestart.csv)

## Evidence ladder

These are exploratory screens on previously examined histories. All times use 16 ticks per second.

1. **Shelter.** At least three linked, unheld pieces must remain identical in membership, links, position, angle, birth tick and revision. A guest qualifies on a moved frond after saving 0.056 incremental energy against alternative cover and its prior position. The guest differs from that frond's mover. Both belong to this era. We reproduce the historical requirement of stability across the threshold tick, then also require the full qualifying credit within the same episode. We do not infer who moved a neighbouring piece from its first link maker.
2. **Return.** The same guest went over 72 units from every member centre on an intervening tick and qualified again over six seconds after the preceding visit. Both credits must be clean in the stricter screen. A repeated-use episode has at least two guests, a 30-second guest span and a return.
3. **Neighbouring shelters.** Two such episodes within 144 units of each other, standing together at least 60 seconds. Each needs 30 seconds of guest span in the overlap, with at least two founding lines across the pair. As in [Homes](Homes.md), a return can be outside the overlap. In four of the 11 social leads the evidence was complete only after one group had changed. In ordinary 71028 at 18,344–21,260 the four visitors divide between two groups, with **zero** using both during the overlap. [Pairs](Data/9.6/Continuity/Pairs.csv)
4. **Settlement candidate.** Require multiple generations of returning users, used physical renewal after the makers died, no vacancy over 60 seconds through that evidence and more activity than comparable opportunities. We detail the gates below. A higher generation number alone cannot demonstrate descent.
5. **Village.** This would also need lasting social relationships, including evidence against matched strangers, loss of a builder, relocation and seasonal change. No place passed the preceding gate. The [earlier sample](Neighbours.md) found 1,214 of 22,810 directional opportunities with prior use of an unchanged shelter in common, only 208 across lines. Our [local encounters](Data/9.6/Continuity/Meetings.csv) require prior guest use inside the disk and report earlier common episodes separately. These are event locations, and pairs of study disks can overlap. Neither gifts nor repeated meetings demonstrate cooperation.

### One fixed location, many structures

We follow a 96-unit disk from the first camera trigger, the first stricter repeated-use episode, and each qualifying pair's overlap start at the midpoint. We keep the centre fixed through the original era or tick 28,800. The clocks for comparisons begin only once all required observations are available. Overlapping disks are descriptions of the same sea. A quiet interval over a minute between qualifying piece credits can contain other activity. A vacancy requires **more than 960 consecutive completed ticks without any living centre inside**, following observed presence. At camera locations 47 ordinary and 48 social histories had quiet intervals. Only 20 in each had a vacancy. All of these vacancies ended before the cutoff. We cannot infer permanent abandonment.

* **People.** A local resident here means a guest with 30 cumulative seconds inside, two local qualifying visits over six seconds apart and a trip beyond 144 units between them. We require the piece and guest inside at each visit. This stricter departure applies across changing structures. We retain separate indicators for parent and child and for unbroken ancestry. Movement through a birth area or toward food can pass this screen.
* **Material.** We track each frond by number and birth tick, then distinguish placement revisions and the two ends of every link. A test for renewal requires a new placement after enrolment and the deaths of all same-era original placement and surviving link makers. A guest must benefit from the repaired placement with its new link still present and at least one uninterrupted original link or a documented restoration of an original link. We also allow different material with a new group centre within 24 units of an original centre, after a full second without a standing group centred there before placement. That geometric rule is a sensitivity screen for replacement. A guest using nearby material alone fails. [Original links](Data/9.6/Continuity/Links.csv) · [Locations](Data/9.6/Continuity/Locations.csv)
* **Outcome.** Among the **13 ordinary pairs in six seas** and **11 social pairs in four seas**, six and three respectively showed such renewal. Two ordinary and one social pair also had returning residents of different generations without a vacancy over 60 seconds through that evidence. Only one remained with a 30-second limit and three with 120 seconds. None of the three had a resident parent and child. No pair passed the comparison gate.

### What else could bring them back?

For the next 120 seconds we count one body-tick per living centre in the disk each tick. One pair lacked full follow-up. The [natural alternatives](Data/9.6/Continuity/Opportunity.csv) are contemporaneous, disjoint from the focal disk and on the same side of the shore. One centres on a never-gripped unlinked frond and one on a food light with at least two lights nearby. Neither disk may contain a handled or linked frond at entry. We allow differences of at most one body, two food lights, one shared light and 60 height units. Rank by those variables, prior 30-second traffic, fertility and sampled cover. The two alternatives can overlap. We record later work at a control, with a separate calculation stopping before that change.

The closest matches were often weak. At first repeated-use sites with shade matches, past traffic was already higher by 16.16 ordinary and 20.49 social Lume-seconds in the preceding 30 seconds. Of the 47 ordinary and 48 social sites, only 22 and 19 had shade matches, 24 and 30 had food matches. Requiring equal current body and shared-light counts, total light counts within one and prior traffic within 15 Lume-seconds leaves four and one shade matches, four and two food matches. No pair had both of these better matches. Missing comparisons cannot establish a benefit.

We therefore also tested [the same place on isolated copies](Data/9.6/Continuity/SamePlace.csv). At enrolment replay the following two minutes with exactly the original incoming light types, coordinates and ticks across the sea. Keep carrying costs and all physical interactions. For movers inside the disk retain either only cover from untouched, unlinked fronds or no cover. All 215 unchanged controls matched the original replay byte for byte. All altered runs took the same incoming supplies. Feeding, later decisions, remains, births and survival can still diverge.

At first repeated-use locations, ordinary cover minus unworked cover alone gave **+7.86 Lume-seconds** per 120 seconds [−6.63, +22.08] and social **+9.00** [−7.08, +26.10]. The neighbouring pairs gave +6.31 [−11.24, +25.89] and −10.23 [−57.02, +32.10] respectively. In Finn's disk, ordinary cover had 1,008 body-ticks versus 1,336 with unworked cover alone. A single verified saving need not bring more visitors. The comparison screen asks for stronger activity than both well-matched natural alternatives and both supply controls. The very small number of comparable pairs leaves this **unresolved**.

## What is a repair worth?

A native repair reduces wear on both ends by 21% when either has an outstanding break from an earlier tick. Of 18,433 ordinary and 18,850 social repairs, only **4,714** and **4,747** rejoined the same two physical pieces within that era. Each frond has at most one holder. Successive movers, or a later guest at someone else's work, do not demonstrate joint hauling.

We sampled the first repair that was the only new link on its tick in each ten-minute block, with the grip and 30 seconds of follow-up inside the block. This gave 144 ordinary and 142 social trials. Two early social blocks had no eligible event. Replay from just before the grip, checking the unchanged copy against the uninterrupted sea. On separate copies omit only the wear reduction, block that actor's grasp of that piece through the observed release, or charge the mover the measured grip and carrying effort a second time as an illustrative repair fee. The fee is capped at remaining energy. Five ordinary and one social mover were already gone at release. The missing pull allows other opportunities and retains attempted-grip costs. We keep deaths and score a dead mover's final energy as zero.

| Mean per sea across sampled pulls | Ordinary | Second Nature |
| --- | ---: | ---: |
| Grip and hauling effort during the pull | 0.16504 | 0.13997 |
| Immediate wear benefit on observed routes, all users | 0.01053 | 0.01238 |
| Of that, benefit to others | 0.00429 | 0.00523 |
| Mover energy at 30 seconds, usual minus no wear reduction | −0.119 [−0.664, +0.400] | +0.103 [−0.944, +1.067] |
| Usual minus missed pull | +1.215 [−1.727, +4.299] | +1.102 [−1.888, +3.899] |
| Usual minus additional charge | +1.891 [+0.479, +3.405] | −0.351 [−2.104, +1.329] |

The immediate comparison holds routes, geometry, other shade and weather fixed. It stops before rehandling, another repair or wear-out of either end, or after 480 ticks. Only 41 ordinary and 44 social pulls remained undisturbed throughout. In each rule 11 sampled repairs saved at least the measured pull effort in that short window. This comparison leaves out the value of moving the cover itself, later use and the cost of foregone movement. Whole trajectories test different questions. There is no consistent case for increasing durability or adding an incentive. [Four branches per trial](Data/9.6/Continuity/Forks.csv) · [Paired effects](Data/9.6/Continuity/Effects.csv)

## Development checks

The [288 half-hour runs](Data/9.6/Continuity/Seas.csv) use the 9.0 native simulation, two previously studied groups of 24 seeds each, both rules and three hand conditions. The historical screen reproduced 399 then 283 ordinary episodes, and 356 then 345 social episodes. The stricter screen gave 386 then 275 ordinary versus 266 then 240 with frozen hands, and 340 then 338 social versus 224 then 310 frozen. The initial advantages weakened in the second half. All 96 grip-disabled runs had zero structures. Disabling grip also removes grip costs. Freezing the hand affects steering and pacing as well as grip. We retained deaths, empty worlds and new populations. [Cohort totals](Data/9.6/Continuity/Counts.csv)

The checks reproduce all 96 ordinary and social [9.0 histories](Data/9.0/Field/Field.csv) at minutes 2, 10, 12 and 30, including world, tide and memory checksums. Ordinary hand controls also reproduce [Homes](Homes.md). The existing histories count once. These are development results, with no fresh confirmation. Intervals are descriptive 95% paired percentiles over 10,000 whole-seed resamples, averaging multiple cases within each seed first. Repeated measures, sparse matches and selection of interesting cases limit inference. We did not adjust for multiple comparisons.

## Repeat the study

From the project root in PowerShell 7 with Node.js 24, MSVC and a Windows SDK run the [standalone tests](../Tests/Continuity9/Run.ps1). They use one worker. All native diagnostics, altered copies and local output stay under `Saved/Continuity9`. There are no player saves.

```powershell
./Tests/Continuity9/Run.ps1 -Smoke -Check
./Tests/Continuity9/Run.ps1
./Tests/Continuity9/Run.ps1 -Phase Report -Check
```

The short run covers 71003, 71009, 71012, 71013 and 71028. The full run covers 71001–71048. Each also checks the classic 306 example and both 709 hashes at 9,600. The last command re-analyses the complete local run. Use `-Tag` for a separate directory. The tables key each replay by seed, social flag (0 ordinary, 1 Second Nature), hand condition and branch where applicable. Site and episode numbers are local to that replay. Identities use founding era and serial, never names or slots. Zero event times indicate missing events. The comparisons use cohort 1 for seeds 71001–71024, 2 for 71025–71048 and 0 for their union. In the opportunity files kind or mode 0 is the focal observation, 1 is unworked shade and 2 is food or the no-shade copy. In the maintenance file modes 0–3 follow the four branches in the order above.

## Observer checks

The [timeline](../Source/Lumenlife/PlaceHistory.h) reads the verified Places copy, including its existing position tracks. No second simulation is needed. [Temporary events](../Source/Lumenlife/PlaceEvents.h) are kept only while Places is open. If a placement, death or history list exceeds 8,192 entries, the panel withholds the incomplete history. The route stays available.

```powershell
./Tests/Landmarks/Run.ps1 -Study Places
./Tests/Continuity9/Run.ps1 -Phase Timeline
./Tests/Continuity9/Run.ps1 -Phase Timeline -Check
```

The [native test](../Tests/Continuity9/Timeline.cpp) checks both rules, earlier cursors, an ambiguous repair, a recycled piece number, deaths, a fresh population, the size limit and unaltered live bytes. It independently scans every body position. With `-Check` after the full census, [the attribution test](../Tests/Continuity9/Attribution.cpp) checks each displayed repair attribution against the actual releasing actor and both ends of the link.

In [96 replays](Data/9.6/Continuity/Attribution.csv) of the same development histories using the 9.2 bridge, the reader recovered 172,089 placements and 31,938 deaths. Of 18,433 ordinary repairs it identified 14,241. Of 18,850 social repairs it identified 14,773. Every reported mover and both pieces matched the native link record. This checks the available events before filtering by a selected location. The reader restarted every 4,800 ticks and at each new founding population. A different rewind boundary can change which repairs have enough evidence.

With a compiled editor, run `./Scripts/VerifyPlaces.ps1 -Editor` and `./Tests/Continuity9/VerifyHistory.ps1 -Editor`. For a packaged build, replace `-Editor` with `-Windows` and the Windows package folder. The additional [eight-view check](../Tests/Continuity9/VerifyHistory.ps1) uses its own run and isolated user directory.

The editor checks passed at 1280×720 and 1920×1080. Each size covered eight history views, ten Places views and 28 Learn views including light history. No run wrote a player save. Both Places checks preserved Sea 709 at tick 9,600 with world, tide and memory hashes 2582052840, 2560111041 and 1353585997.

In Sea 71012 the list originally showed the shelter's top return while the timeline followed a different visit. We checked the corrected row at both sizes. It keeps frond #95 and tick 19,553 selected even on the last page, where #234 uses #65 at tick 21,946. The shelter list still ranks returns first.
