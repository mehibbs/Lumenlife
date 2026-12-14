# Does one district depend on another?

**We saw travel between sheltered places. We could not establish that one depended on the other's shade.** Four comparisons had two full minutes of follow-up. The largest drop at the other location was 204 body-ticks, or 12.75 Lume-seconds. The [preselected threshold](Data/10.6/Settlement/Protocol.md) was 480 body-ticks. Two more comparisons ran out of recorded history after 10.5 seconds.

## Following the same place

The [9.6 study](Continuity9.md) followed 215 locations in 96 ordinary and Second Nature histories. Only the 24 midpoints of neighbouring shelter pairs have individual presence intervals in the archive. Each midpoint supplies **one** district centre. The other 191 locations lack those tracks. Their traffic is unknown.

The [district reader](../Tests/Districts/README.md) keeps each 96-unit disk in enrolment order if it neither touches nor overlaps one already kept in that era. That leaves 15 disks after nine exclusions. Four worlds have more than one retained disk, giving six disjoint pairs. All six enter this comparison, including two with no observed journey.

The [route records](Data/10.6/Settlement/Routes.csv) contain 45 completed journeys by 34 travellers, including 11 return legs. Five journeys have a guest credit on both stays. Only two have both qualifying exposures entirely within those stays after enrolment. In ordinary Sea 71014, epoch 2, #312 qualified on #182 in district 4 at tick 22,017. It remained there through 22,151, entered district 3 at 22,198 and qualified on #176 at 22,270. That journey belongs to the intact history. Its endpoints do not establish why the Lume travelled.

## Interrupting shade at the source

The later district to enrol is the source. At that completed tick we copy the world. For movement inside the source only, we remove shade from handled, placed or linked fronds. Untouched, unlinked cover remains available. We leave grip costs, links, weathering, food, social rules and the learner in place. Other histories can then unfold.

The primary comparison holds incoming light times, types and positions fixed across the sea. An intact copy supplies the arrival record. A sham evaluates the same shade condition while leaving the discount in place. Each intact and sham endpoint matched the uninterrupted context byte for byte. The changed source reproduced the [9.6 same-place control](Data/9.6/Continuity/SamePlace.csv), including its native hashes. The new measurement counts every living centre in the **other** disk each completed tick, starting one tick after enrolment. Two Lumes staying for one second contribute 32 body-ticks.

| Sea | Source → target | Start | Ticks observed | Target intact | Target interrupted | Drop, fixed arrivals | Drop, ordinary arrivals |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 71002 Second Nature | 4 → 3 | 18,813 | 1,920 | 953 | 749 | 204 | −365 |
| 71009 ordinary | 4 → 3 | 23,687 | 1,920 | 1,223 | 1,091 | 132 | 257 |
| 71009 ordinary | 5 → 3 | 28,632 | 168 | 134 | 134 | 0 | 0 |
| 71009 ordinary | 5 → 4 | 28,632 | 168 | 148 | 148 | 0 | 0 |
| 71010 Second Nature | 5 → 3 | 17,010 | 1,920 | 1,011 | 1,047 | −36 | −489 |
| 71014 ordinary | 4 → 3 | 20,445 | 1,920 | 1,464 | 1,427 | 37 | 76 |

The [outcomes](Data/10.6/Settlement/Outcomes.csv) show body-ticks. A negative drop means more activity after interruption. The two short observations share one source intervention. Both end at the study cutoff, tick 28,800. Neither supplies a two-minute result. The six rows describe five interventions in four previously studied worlds.

**Incoming supply mattered in 71002.** The direction of the change reversed when the two seas generated their own food arrivals. Even with identical deliveries, eating, deaths and use of resources can change what remains available. In every complete comparison local resources and target cover differed before the window closed. None of the sources had both balanced [natural alternatives](Data/9.6/Continuity/Opportunity.csv) at enrolment. The raw differences are observable. The stricter test of dependence remains unresolved for all six pairs.

## Settlement and continuity

The [site checks](Data/10.6/Settlement/Sites.csv) keep the original 24 locations, including those excluded from the disjoint map. Nine had a qualifying historical renewal after the original makers died. Three also had returning residents of different generations without a vacancy longer than 60 seconds through the required evidence. The comparison requires both balanced natural alternatives, more activity than each, and greater activity than both fixed-supply copies at that same location. No location had both balanced alternatives.

| Maximum vacancy | Locations with renewal and turnover through the evidence, of 24 | Full settlements | District pairs within the limit after joint enrolment, of 6 |
| --- | ---: | ---: | ---: |
| 30 seconds | 1 | 0 | 4 |
| 60 seconds | 3 | 0 | 6 |
| 120 seconds | 3 | 0 | 6 |

These clocks answer different questions. The first follows a location from its original overlap until both renewal and resident turnover are documented. The last checks both districts from joint enrolment through the remaining history. A vacancy begins only after observed presence. A limit is exceeded on the next empty tick after the stated duration.

The service comparison keeps renewal, turnover and controls together at one location. All six pairs had earlier guest use of shade at both ends. [Drift](Guide.md#where-food-gathers) and [footing](Crossings.md) supplied no second verified guest service here. Two pairs had travellers from at least two founding lines, three had both directions and three showed later travel in the next generation of a line. All six lacked a qualifying settlement and distinct functions. The historical renewal test also differs from demonstrating [restoration of a lost service](Renewal.md).

## Reproduce the comparison

Use Node.js 24 for the archive check. The [native runner](../Tests/Settlement106/Run.ps1) uses PowerShell 7, MSVC and a Windows SDK. It instruments private source copies under `Saved/Settlement106J` and runs one process at a time.

```powershell
node Tests/Settlement106/Report.cjs check
./Tests/Settlement106/Run.ps1 -Phase Smoke -Verify
./Tests/Settlement106/Run.ps1 -Phase Cases -Verify
```

Smoke repeats ordinary 71014. Cases includes it once and checks all [four world endpoints](Data/10.6/Settlement/Worlds.csv). In [Arms.csv](Data/10.6/Settlement/Arms.csv) rows 0–2 per pair are intact, sham and interrupted with ordinary supply. Rows 3–5 repeat those conditions with recorded arrivals. Each arm starts from the recorded world, tide and social hashes. The four control arms preserve the intact trajectory.

* `firstOffer` dates the first different proposed light. `firstMismatch` refers to the delivered sequence. The recorded arrivals must match even when proposals differ.
* `firstState`, `firstMotion`, `firstDraw` and `firstCount` record the earliest difference from intact in the context, population or positions, random state and target occupancy count respectively. Zero means none observed in the available window.
* `sourceFood` and `targetFood` date the first change to local food slots, edible remains or sampled fertility at the centre. Cover checks compare potentially relevant unheld pieces out to 168 units, the disk radius plus the native shade search radius. They compare unworked cover at the source and all cover at the target. A difference can precede any visit.
* `worked` counts movement samples with positive worked cover during a mask evaluation. `effective` counts actual cost increases in the interrupted arm. `removed` sums the immediate extra movement debit on that arm's own path. None of these counts is a guest qualification.
* `rawThreshold` records a drop of at least 480 body-ticks in a complete window with actual interruption. `downstream` also needs the matched alternatives, availability and service checks. An unknown value cannot qualify.
