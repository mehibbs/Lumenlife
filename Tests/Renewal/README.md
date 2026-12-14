# Checking shade after a rejoin

These Node.js 24 checks read [the 9.6 study](../../Notes/Continuity9.md), [the renewal records](../../Notes/Renewal.md) and synthetic fixtures. They never step a world or write a report.

```powershell
node Tests/Renewal/Check.cjs
node Tests/Renewal/Fixtures.cjs
node Tests/Renewal/Audit.cjs
```

`Check.cjs` keeps the camera, first repeated-use and neighbouring-pair samples separate. It checks all three hand conditions, compares the usual endpoints with the field and attribution records, and rechecks renewal, residency and vacancy for the archived pairs. The extra placement count combines repeated visits and overlapping disks by sea, ecology, era, frond number, birth tick, revision and placement tick. Each sea has equal weight in the traffic comparison. An unavailable natural match stays missing.

Two optional inputs allow closer checks with existing records.

```powershell
node Tests/Renewal/Check.cjs $TimelineLog
node Tests/Renewal/Trace.cjs Saved/Continuity9/Study-Smoke
```

* Pass one or more completed [Timeline](../Continuity9/Timeline.cpp) logs to check the player vacancy in social Sea 71012. The selected frond and pair midpoint have different 96-unit disks. The archived presence intervals cover the midpoint only.
* Point `Trace.cjs` at the raw CSV directory of an existing [Continuity9](../Continuity9/Run.ps1) smoke run. It checks both usual-hand histories for each of the five regression seeds against the archived endpoints. This subset overlaps the full sample.
* With the independent service archive present, `node Tests/Renewal/Audit.cjs Notes/Data/10.5/Service` checks shared states, release flags, wear, both vacancy clocks and the 21 ordinary guest steps with observed, disabled and passive cover.

## What the tests establish

The trace looks for a narrow case. A guest used a worked frond in an original shelter. The partner was present without that connection immediately before a later placement. The same two physical pieces then rejoined. The new mover survived the release, belongs to a later generation than all original placement and surviving link makers, and has a recorded line to a founder. All those makers must have died before release. Another Lume must earn at least 0.056 incremental shade credit entirely in the episode opened by the placement. A change in pose, holding, membership, revision or links ends a [9.6 episode](../Homes/Homes.c).

That sequence can identify a rejoin worth inspecting. A missing connection alone cannot prove loss of shade. The fixtures require the makers' deaths and a matched opportunity showing lost service for another visitor before the final grip. They also test complete coverage, known release causes and two checks over the later guest's exact steps. One retains passive cover without the new work. One keeps the placement and disables its effect. Each must fall short of qualifying and leave at least 0.056 incremental saving attributable to the work. Matching is an input to these synthetic tests. The archived two-minute traffic comparisons cannot supply either guest comparison.

## Native checks

Use PowerShell 7 and the [Windows C++ tools](../../Notes/Build.md). Each phase builds its own standalone C test and writes to `Saved/Renewal105J`. Pass the same `-Tag` to use a different scratch directory. The first three commands reproduce the two ordinary histories, the controlled movements and the three bounded guest comparisons.

```powershell
./Tests/Renewal/Run.ps1 -Phase Timeline -Check
./Tests/Renewal/Run.ps1 -Phase Placement -Check
./Tests/Renewal/Run.ps1 -Phase Guests -Check
```

The five-sea pilot and its extension are separate from the constructed controls. Run these in order to reproduce the census.

```powershell
./Tests/Renewal/Run.ps1 -Phase Pilot -Check
./Tests/Renewal/Extend.ps1 -Check
```

The extension checks the two pilot tables first, then uses the same executable in two processes for 71005–71024 followed by two for 71025–71048. Combine the four pilot seas starting at 71001 with the extra rows for the 48-sea totals. Keep 709 separate. Checkpoints are cumulative. Sum only tick 28,800 for final counts.

* `Timeline` retains completed coordinates and hashes. `Changes` lists relevant releases and ordered endpoints. Multiple joins can share a single release. Breaks carry no attributed mover. Flags follow [LumeRenewal.h](../../Source/ThirdParty/Lumen/LumeRenewal.h). `Shade` measures the movement before that tick's contact and haul.
* `Placement` compares 100, bypass and enabled 105. The earlier structure copy keeps the loose reed in place. The bypass allows the native pull and omits only the extra binding. Each comparison records cumulative credit after 16 and 32 steps.
* `Pilot` and `Census` contain release counts and reference hashes. `Turns` and `AdditionalTurns` record every short-centre release meeting the angular threshold, including failures and deaths. Peer columns list eligible sockets in order. `multiple` counts candidate releases sharing a tick with another release. `interference` counts disagreements in eligibility or peer identity on the enabled copy.
* `Guests` starts each fork at the preceding tick and retains the two final hashes. `changed` ends attribution to an unchanged group. `firstDifferent` marks the first detected difference in positions, deaths, population, identities or random state between branches. A zero means none observed in the window. The raw and unbound discounts use the same observed movement samples and the two endpoint histories, including their different weathering.
