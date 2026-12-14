# Reading the crossing records

See the [field protocol](Protocol.md) and [findings](../../../Crossings.md). Rules 100 and 104 have still water. Rules 103 and 10401 have drift. Only 104 and 10401 apply footing. One sample comprises the same seed under all four rules. The five initial seas include 709 for regression only. The first 24 include 71001–71004 once. The repeat is 71025–71048. All times use 16 ticks per second.

## Checks

From the root, use PowerShell 7 and Node.js 24. The first command reads the archived evidence and regenerates the summaries in scratch. The second needs the [Windows native tools](../../../Build.md) and runs only fabricated cases and historical checks.

```powershell
./Tests/CrossingEvidence/Run.ps1 -Phase Check
./Tests/CrossingEvidence/Run.ps1 -Phase Fixtures
```

For a fresh reproduction, start with an empty `Saved/Crossing104F` in a separate checkout. The [runner](../../../../Tests/CrossingEvidence/Run.ps1) uses a scratch copy of the core for the historical active learner counters, matching control observations and read-only input and signal records. It writes no production files. Run in order with a single worker by default or at most three parallel sea processes for the extensions.

```powershell
./Tests/CrossingEvidence/Run.ps1 -Phase Build
./Tests/CrossingEvidence/Run.ps1 -Phase First
./Tests/CrossingEvidence/Run.ps1 -Phase Pilot
./Tests/CrossingEvidence/Run.ps1 -Phase Development -Workers 3
./Tests/CrossingEvidence/Run.ps1 -Phase Repeat -Workers 3
./Tests/CrossingEvidence/Run.ps1 -Phase Report -Verify
```

First covers 709. Pilot adds 71001–71004. Development adds 71005–71024 and Repeat adds 71025–71048. Each stage checks the preceding stage. The executable digest must remain constant. Report reads the raw records in scratch and compares all compact tables with this archive when given `-Verify`. Check alone cannot reconstruct a trajectory. The protocol was fixed at `9b26f34`, native implementation at `9f9d869` and tested survey reader at `dca0591`.

## Source tables

* [Field](Field.csv) records cumulative checkpoints for each rule and seed. `bodyTicks` is the original start-of-tick exposure. `actorTicks` covers incoming movement samples, which also include new founders on repopulation. The open-water count is zero dry body fraction. A bearing tick requires actual positive contact. Recovered ticks additionally require a positive speed change. `sharedLoad` counts reed-ticks with more than one traveller. `transactions` counts actual positive use debits, once per reed and tick. `totalWear` sums stored use debits. `wear` sums their allocations across actors. `passive` counts pre-movement wear and `haul` is the net subsequent change from haul and rejoining, which can be negative. These last two measures are available only with footing records. Their zeros in the control arms mean unobserved.
* `shade` is the actual energy saved over uncovered movement. `incremental` counts the narrower native placement credit. `shared` retains the native guest threshold of 0.056. `shadeTravel` counts movement with positive shade and no bearing. `firmShade` and `wetShade` are its firm bank and wet centre subsets. `grip` and `carry` record the actual debits including releases. The historical `gripCost` and `loadCost` cover retained loads. All are already part of cost.
* [Ledger](Ledger.csv) keeps every journey in its seed, rule and entry load group, including zeroes. `unanchored` includes missing and stale firm origins. `noOrigin` counts those that reach a firm bank in time. `stable` excludes passages with a changing waterline or unresolved terrain. `allWet` requires some relief on every wet centre sample but can involve different joints. Only `spans` keeps the same bank-spanning physical connection. `shadeOnly` counts stable passages with positive shade and no observed bearing. Interruptions can overlap end states.
* [Passages](Passages.csv) includes every distinct-bank passage with any wet relief and the first completed, uninterrupted shaded passage without bearing for each available seed, rule and load group. Each row identifies a traveller by era, serial and birth. Bank numbers refer to the lowest one-based vertex in each connected dry component at the anchor waterline. A traveller already on the destination bank at the start of a tick incurs no further step in that journey.
* [Trials](Trials.csv) retains every selected omission, including deaths and failures. `prior` and `priorTide` are the world and tide hashes at entry minus one. `hash` and `tide` are the observed entry hashes. `piece` and `peer` identify the first loaded foot's reed and its touching partner. The physical test separately intersects all qualifying pairs across the journey. `on` and `off` refer to normal motion and the focal omission. The mask preserves pressure and shade calculation. It removes only focal relief and use wear. Omitted relief and allocated use debit are checked to be zero. `motor`, `surface`, `rng` and `supply` give the first later differences in focal motor outputs, frozen material or waterline, random state and incoming food. Zero means no observed difference before both journeys ended. Later costs describe potentially diverging paths. Slip sums require the corresponding bearing-tick denominator.
* [Differences](Differences.csv) gives the first detected tick difference between a support-enabled sea and its control. The travel digest uses the actor ID, final XY and energy. The material digest uses birth, XY and wear. These compact detectors supplement the full checkpoint hashes. Zero means no detected difference.

End codes are 1 return, 2 distinct bank, 3 death, 4 observation limit, 5 study cutoff, 6 identity or record loss and 7 firm arrival without a qualified origin. Flags combine 1 changed waterline, 2 load change, 4 unknown shade, 8 lost joint and 16 unresolved terrain. A zero actor or reed key is absent. Birth tick zero can be genuine.

## Derived tables

[Totals](Totals.csv) counts events by block and rule, excluding 709. `sameBank` counts paired passages to the same destination, `earlier` and `later` compare the steps to that destination and `dearer` compares actual motion debit. [Comparisons](Comparisons.csv) summarises the [90 margins](Margins.csv) and 30-minute net effects. The [allocation table](Allocation.csv) reports paired changes, directional counts and individual intervals. Each seed has equal weight. The [historical procedure](../../10.0/Field/Protocol.md) uses paired resampling and exact discordance bounds. A favourable point estimate cannot clear an uncertain lower bound.
