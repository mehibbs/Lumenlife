# Checking shade after a rejoin

These Node.js 24 checks read [the 9.6 study](../../Notes/Continuity9.md) and synthetic fixtures. They never step a world or write a report.

```powershell
node Tests/Renewal/Check.cjs
node Tests/Renewal/Fixtures.cjs
```

`Check.cjs` keeps the camera, first repeated-use and neighbouring-pair samples separate. It checks all three hand conditions, compares the usual endpoints with the field and attribution records, and rechecks renewal, residency and vacancy for the archived pairs. The extra placement count combines repeated visits and overlapping disks by sea, ecology, era, frond number, birth tick, revision and placement tick. Each sea has equal weight in the traffic comparison. An unavailable natural match stays missing.

Two optional inputs allow closer checks with existing records.

```powershell
node Tests/Renewal/Check.cjs $TimelineLog
node Tests/Renewal/Trace.cjs Saved/Continuity9/Study-Smoke
```

* Pass one or more completed [Timeline](../Continuity9/Timeline.cpp) logs to check the player vacancy in social Sea 71012. The selected frond and pair midpoint have different 96-unit disks. The archived presence intervals cover the midpoint only.
* Point `Trace.cjs` at the raw CSV directory of an existing [Continuity9](../Continuity9/Run.ps1) smoke run. It checks both usual-hand histories for each of the five regression seeds against the archived endpoints. This subset overlaps the full sample.

## What the tests establish

The trace looks for a narrow case. A guest used a worked frond in an original shelter. The partner was present without that connection immediately before a later placement. The same two physical pieces then rejoined. The new mover survived the release, belongs to a later generation than all original placement and surviving link makers, and has a recorded line to a founder. All those makers must have died before release. Another Lume must earn at least 0.056 incremental shade credit entirely in the episode opened by the placement. A change in pose, holding, membership, revision or links ends a [9.6 episode](../Homes/Homes.c).

That sequence can identify a rejoin worth inspecting. A missing connection alone cannot prove loss of shade. The fixtures require the makers' deaths and a matched opportunity showing lost service for another visitor before the final grip. They also test complete coverage, known release causes and two checks over the later guest's exact steps. One retains passive cover without the new work. One keeps the placement and disables its effect. Each must fall short of qualifying and leave at least 0.056 incremental saving attributable to the work. Matching is an input to these synthetic tests. The archived two-minute traffic comparisons cannot supply either guest comparison.
