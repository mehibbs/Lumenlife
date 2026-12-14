# Reading the native route records

The [findings](../../../Routes.md) and [protocol](Protocol.md) distinguish activity, journeys, shade and loads. Use PowerShell 7 and Node.js 24. The offline check reads this archive, the 9.0 and 9.6 controls and the [historical reader](../../../../Tests/Districts/README.md). It reconstructs the journeys from the archived native stays and credits, tests the path measurements and regenerates the pair table.

```powershell
./Tests/RouteEvidence/Run.ps1 -Phase Check
```

For a native reproduction, use the [Windows C++ tools](../../../Build.md). Start with fresh scratch under `Saved/Routes106F`. Keep this sequence in order.

```powershell
./Tests/RouteEvidence/Run.ps1 -Phase Smoke
./Tests/RouteEvidence/Run.ps1 -Phase First
./Tests/RouteEvidence/Run.ps1 -Phase Others
./Tests/RouteEvidence/Run.ps1 -Phase Controls
./Tests/RouteEvidence/Run.ps1 -Phase Report -Verify
```

Smoke compiles the reader and saves ordinary 71014 at tick 1920 after the historical hash check. First resumes that exact state. Others runs 71009, 71002 and 71010 sequentially using the same executable. Each sea ends at 28800. The reader retains every living position from 7000, before the earliest tracked location. Controls inspects saved enrolment frames without advancing play. Report reconstructs all ten tables in scratch. Verification compares their contents to the archive, ignoring line endings.

## Identity and evidence

* [States](States.csv) gives the 45 completed states checked against a replay from the preceding 160-tick checkpoint. Copies matched byte for byte. The four trajectories used 115,200 ticks and the unchanged replays used 5,219 additional ticks. The 16 historical checkpoints matched their [9.0 counterparts](../../9.0/Field/Field.csv). [Projector](Projector.csv) gives selected states for the two travellers in ordinary 71014. The increment there is the single threshold-tick increment.
* [Stays](Stays.csv) has all 1,253 native intervals at the 15 candidate locations in these four worlds, including overlaps. Select by seed, social flag, era and site. Social 0 is ordinary wild and 1 is Second Nature. Entry is the first observed appearance of an animal. Birth can precede entry for a new founding population. Death zero means no death observed through the cutoff.
* [Credits](Credits.csv) has 658 clean payments at a local frond. In 589 the guest also lay inside at payment. Repeated rows across overlapping sites are retained for comparison with [9.6](../../9.6/Continuity/Use.csv). Count use only for a retained district with the guest inside. Each exposure needs a stable linked group of at least three unheld pieces and a native threshold crossing after at least 0.056 incremental energy within the same episode. The guest and mover must be different, from the same era. The saved value is the cumulative episode credit.
* [Legs](Legs.csv) dates each journey. `sourceUse` is the last eligible origin payment, `targetUse` the first destination payment. The full flag asks if each stay contains a whole qualifying exposure. Only exposures begun after joint enrolment can supply that stricter result. The back flag marks a reversal of the preceding journey by that life. Duplicated payment references across consecutive legs do not imply separate benefits.
* [Paths](Paths.csv) joins by leg number. All 24,093 positions are actual completed samples from the last tick inside through arrival, with no interpolated path. Restore decimal XY to native single precision before measuring. The held count includes both endpoints. A continuous carry requires one unbroken identity comprising slot, birth and grip tick. The shaft length column in Legs measures movement of the frond's centre between adjacent samples with that same grip. It omits displacement before the first observed grip or after the last.
* [Interruptions](Interruptions.csv) distinguishes a same-site re-entry, a departure too early for the destination, death and cutoff. A zero departure means no living exit. The missing-data fixture prevents a journey across an unknown interval.
* [Pairs](Pairs.csv) reports six pairs, including zeroes. The three sets count all journeys, those with local guest credit on both stays, and those with full exposures at both ends. Successive means a later journey by the next generation of the same founding line. Direct parentage is checked separately. The longest vacancy starts after observed occupancy and is clipped to the joint window.

## Comparisons

[Local](Local.csv) checks the historical [opportunity table](../../9.6/Continuity/Opportunity.csv). Source zero means a single location at its own enrolment. Body-ticks, user counts and the selected centres match the historical measurements. [Controls](Controls.csv) uses a joint enrolment instead. The source is held fixed. Target is the actual destination site, and the row's XY describes the disk tested in its place. Kind 0 is the observed site, 1 unworked shade, 2 food. Missing centres have slot zero and unavailable counts of −1. The candidate count is `possible`, while `within` gives the count meeting the initial bounds. If only an unmatched diagnostic is available, `within` is zero even when the slot is present.

Read `out` and `back` as actual journeys toward and away from the target in the comparison window, and `controlOut` and `controlBack` for the substituted disk. Here back identifies direction, independently of the individual return flag in Legs. The clean columns repeat both counts over a common shorter interval. For an exact historical control the recorded first work sets that limit. Otherwise the proximity check ends before a carried centre comes within 162 units, allowing 96 for the disk and 66 for a possible joint. This bound may stop early and cannot establish a precise manipulation time. Location matches and shared time windows are correlated. An unmatched result stays unresolved.
