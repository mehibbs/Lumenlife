# Travel between fixed locations

Run these commands from the project root with Node.js 24. The first checks
fixtures and archived results. The second prints the full JSON report.
Both read only [the 9.6 tables](../../Notes/Data/9.6/Continuity) and local test code.

```powershell
node Tests/Districts/Check.cjs
node Tests/Districts/Study.cjs
```

## Reading the records

One [9.6 neighbouring pair](../../Notes/Continuity9.md#evidence-ladder) supplies
**one** location, the fixed midpoint of two nearby shelters. Only these
locations have individual presence intervals in the archive. Camera and
first repeated-use records stay in the coverage count. Missing tracks say
nothing about the presence or absence of traffic.

Within each run, seed, rule and era, take the focal centres from
`Opportunity.csv` in enrolment order, breaking ties by site number. Keep
each closed 96-unit disk whose centre is more than 192 units from all
previously retained centres. Enrolment is the tick when the evidence was
available, which can be later than the shelter overlap. Inspect all remaining
pairs through the end of the era or the archive cutoff. Multiple pairs
from one world share observations.

| Reading | Evidence required |
| --- | --- |
| Journey | One animal's last tick in one disk and next entry into a different enrolled disk, both strictly after both enrolments. Match serial, entry and birth when available. The archive supplies entry only. |
| Return leg | The same animal reverses its preceding journey. A same-site re-entry, a missing interval, a death or the cutoff cannot complete a new journey. The separate 9.6 shelter return rule is unchanged. |
| Carry | An uninterrupted holding record for that animal and material through both endpoints. A null field leaves the load unknown. |
| Shade at enrolment | A clean 9.6 guest credit of at least 0.056 on a moved frond, with both guest and frond inside when the threshold was reached. This is a historical observation. |
| Use at both ends | A local credit on each of the two stays for the traveller. The stricter `entire` count also requires each exposure to start within that stay after enrolment. A shared endpoint remains one credit. |
| Independent and recurring travel | Separate counts for two founding lines, both directions and a later journey in generation g + 1 of the same line. Direct parentage has its own field. The report repeats the tests for travellers with both credits. |
| Vacancy | After observed presence, no living centre in the disk for over 960 consecutive ticks. Clip each site's empty periods to the joint observation window. Also check 480 and 1,920 ticks. Missing history breaks the clock. |
| Different services | Each district needs its own verified function at enrolment. Only shade qualifies here. Meals, retention, footing and passing traffic cannot supply a second function. |

The end-of-record checks ask whether either endpoint met each historical
condition. The complete 9.6 settlement test must pass at one location.
Evidence from two partial locations cannot be combined to pass it. The
natural comparisons require both balanced food and unworked shade matches.
The local copies compare activity under equal incoming supply. An unknown
result withholds qualification.

The disruption fixture tests whether body-ticks at the **other** location
drop by a specified amount over the next 1,920 ticks. It requires an intact
copy, an agreeing sham, interruption at the source alone, matched initial
state, incoming supply, local availability, unrelated services and both
natural alternatives. Its example threshold tests arithmetic only.
The archived copies measure the changed location itself. They supply no
downstream comparison or empirical threshold.

## Reading a map

The offline `snapshot(observe(history, tick))` returns a frozen view through a completed
tick. It keeps up to eight disks, the latest 32 legs, 16 unmatched exits,
eight missing intervals and eight recent empty intervals per disk, plus
the longest empty interval and list totals. Site overflow withholds the
map. The analysis uses the full intervals before display limits. Endpoints
date a journey at 16 ticks per second. The archive gives no intermediate
coordinates, route shape or evidence of intention.

## Check the published tables and native projection

```powershell
node Tests/Districts/Tables.cjs
./Tests/Districts/Run.ps1
```

The first command compares the [six tables](../../Notes/Data/10.6/Districts)
with a fresh reading of the 9.6 archive. Add `--write` to regenerate them.
The second compiles the [C++17 reader](../../Source/Lumenlife/DistrictRoutes.h)
with MSVC and the Windows SDK in PowerShell 7. It uses synthetic pictures
and the 71014 membership fixture, writing only under `Saved/Districts106K`.

The live reader retains the first eight disjoint pins and reports omitted
sites with `ClippedSites` and `Complete=false`. Each book covers one verified
cursor and era. The caller owns that book and verifies the run and rules.
`Sample` reads one position inside the selected traveller's clip. A study
can supply fixed centres and checked guest receipts instead of live pins
and shelter visits. See [the findings](../../Notes/Districts.md) for the
different meanings of the historical and live counts.
