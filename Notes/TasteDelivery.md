# Delivery checks for A Taste for Light

The comparison uses the same Windows Shipping build for Endless Forms
(rule 110, `-LumeEndlessForms`) and A Taste for Light (rule 112,
`-LumeTaste`). Each arm has its own native reference. The populations
can diverge before the measured window, so a difference in frame time
includes the cost of drawing and advancing different histories. See
the [protocol](Data/11.2/Delivery/Protocol.md) for the workload, order,
stopping rules and tolerances. Native cost measurements are separate.

## Untimed checks

Use PowerShell 7.4 or later, Node.js, MSVC x64, a Windows SDK and a Git
checkout. The default command uses scratch directories and launches no
game. It checks synthetic captures, retries, malformed reports, save
identity and clock misses. It also compiles the live counters and an
independent native reader.

```powershell
./Tests/TasteDelivery/Run.ps1 -Phase Check
node Tests/TasteDelivery/Reference.cjs smoke Notes/Data/11.2/Delivery/Smoke
```

In the [short native comparison](Data/11.2/Delivery/Smoke/SmokeEndpoints.csv)
on 71038, both rules gave the same world and tide hashes at 54, 216
and 648. They differed at 2,160. The [decision trace](Data/11.2/Delivery/Smoke/SmokeLive.csv)
starts at 980 and ends at 1,020 with 219 decisions and ordered digest
4,184,760,866. The [opening states](Data/11.2/Delivery/Smoke/SmokeOpenings.csv)
show separate growth and digestion hashes. These are correctness checks.
They contain no performance measurements.

## Stage a candidate

Run from the root of the clean integrated checkout. Use a short fresh
tag. Prepare and Endpoints make no measurements. The reader under
`Saved/TasteDelivery/Readers/<tag>` compares uninterrupted native history
with a separately compiled DLL advancing 810 fixed draws. It checks the
population at each draw and all final context and history bytes. The
16 endpoints include all eight archived rule 110 controls. Use a new
reader tag if the native inputs change.

```powershell
$gate = './Tests/TasteDelivery/Run.ps1'
$tag = 'TD112a'
& $gate -Phase Prepare -Tag $tag
& $gate -Phase Endpoints -Tag $tag
```

Set `$Windows` to the packaged folder containing Engine and Lumenlife.
Verify build provenance before sealing. The seal records the source
revision and observed executable and cook hashes. The optional
`-ShippingSHA256` argument compares the inner executable to an
independently recorded digest. Keep that checkout and package fixed
through the run.

```powershell
& $gate -Phase Seal -Tag $tag -Windows $Windows
& $gate -Phase LiveBuild -Tag $tag
& $gate -Phase Frames -Tag $tag
& $gate -Phase Live -Tag $tag
& $gate -Phase Report -Tag $tag
```

Only LiveBuild invokes Unreal. It builds a separate instrumented
executable from a fresh source export and copies the original cook.
Use `-Engine` on that phase to select another UE 5.8 installation.
Frames launches production. Live launches the diagnostic. Reserve an
idle host for these operations. Keep the complete output directory,
including contaminated runs and any valid misses. A capture failure
stops its phase. A threshold failure is reported after writing the
tables. A completed Frames phase with a slow comparison still permits
the separate Live phase.

For a full repeat of the fixed comparisons, reuse the checked native
references with a fresh delivery tag. This repeat has no live report.

```powershell
& $gate -Phase Seal -Tag TD112b -NativeTag $tag -Windows $Windows
& $gate -Phase Frames -Tag TD112b
& $gate -Phase Report -Tag TD112b
```

## What is verified

* Both Shipping summaries report blueprint hashes. Only 112 appends
  the taste hash. Each launch must match its own tick, population range,
  quality tier and reported component hashes. The native history and
  RNG columns supply references for values absent from the Shipping log.
* Ten independent 30-second windows and one 300-second window use 91638
  at 10× under 112. Every live frame must agree with replay on delivered
  steps, cursor, population, held count, RNG, decisions and decision order.
  The diagnostic observes completed decisions. The independent reader
  counts due decisions before movement and checks replacement founders.
* The reader hashes the start, warm boundary, final tick and actual save
  dates. The sustained run must produce two schema 112001 TasteAuto
  saves under `ProofWorlds112`. Check the world bytes, both extension
  hashes, tide, social and shore hashes at the corresponding replay tick.
  The diagnostic leaves player saves in `Worlds112` alone.

## Recheck a portable archive

Under `Saved/TasteDelivery/<tag>`, retain `Openings.csv` and `Endpoints.csv`.
For fixed comparisons include `Frames.csv`, `Frames-ms.csv`, `Pairs.csv`
and `Summary.csv`. For live delivery include `LiveSummary.csv`,
`LiveStates.csv` and `Autosaves.csv`. Keep machine paths, the local seal,
diagnostic package and save payloads outside the published tables.

```powershell
node Tests/TasteDelivery/Archive.cjs "Saved/TasteDelivery/$tag" both
node Tests/TasteDelivery/Archive.cjs Saved/TasteDelivery/TD112b frames
```

The archive checker accepts optional uppercase Shipping and diagnostic
SHA-256 digests after the phase. It checks the recorded evidence even
when a performance limit was missed. Use Report on the original run
for the raw captures, per-frame native replay and decision on thresholds.
