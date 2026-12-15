# Checking the 13.x refactor

The reference is the final **12.9 Long Return** release at `9d9700c0d2064f18b799a2eddd098f0e7513a37a`. Its Windows Shipping executable has SHA-256 `7D451304E1DF6E50253C89DB98DB8B70D98D51B7F190D0596C4912CDA92C5977`. Use a copy of an archived release for comparisons. The staged game changes on each build.

## Repeat the controls

Use Windows x64, MSVC 14.44.35207, SDK 10.0.26100.0 and the repository's C11 `/O2 /fp:strict /MD` build. Keep floating-point evaluation order and every random draw. Preserve the original reference files on failure. Compare the first differing tick before looking at later behaviour.

```powershell
./Tests/Parity/Run.ps1
./Scripts/BuildCore.ps1 -Test -CheckEndpoints
./Scripts/Intelligence.ps1 -Test Replay
./Scripts/Intelligence.ps1 -Test Probe
./Scripts/Wild.ps1 -CheckOnly
./Tests/Social/Recognition.ps1 -Smoke -Check
./Tests/ShoreReplay/Run.ps1
./Tests/TasteReplay/Run.ps1
node Tests/ReturnFrames/CheckReview.cjs
```

Compare Zora's two branches and the isolated lessons with the [recorded trials](Data/6.0/). Compare fixed-seed Wild and social encounters, then all six live rules for seeds 91932 and 91638. Check native state **and** history, including the 159-tick reconstruction. A matching classic world hash alone misses some of the later sensors and records. Use the [Windows checks](Build.md#checks) with a fresh user directory for every packaged proof. Keep the ordinary world, its autosaves and the observer's pages apart from the test data.

The [native comparison](../Tests/Parity/README.md) checks every tick through 11,760 against a separately compiled 12.9 reader. It records 216 checkpoints across 27 cases and includes a deliberate one-bit error. The original Windows release also passed 13 cold restores across rules 2, 3, 4 and 112. Each re-export matched the original bytes. The save point, a 159-tick rewind, the return and a further 480 ticks matched uninterrupted simulation in all 52 comparisons.

## Check an old save with the current reader

Run `./Tests/SaveCompatibility/Run.ps1` from a full checkout. A [12.9 writer and a separate reader](../Tests/SaveCompatibility/README.md) exercise twelve manual saves across the six live rules and the older Shore control. Keep the original filenames. The reader compares the re-export and checks the full native context and history at the save, 159 ticks earlier, back at the save and 480 ticks later. A damaged payload and a deliberate history error check that failures are visible.

The test creates its own profiles. For a packaged comparison, start each release with a distinct `-UserDir` and follow the [player guide](Guide.md#worlds-and-saves). Check each manual save on a copy. The save format and rule prefixes stay at 12.9 while the active release chooses the storage folder. A matching file alone cannot verify that the camera, journal and selection return to the right view.

## Repeat the native measurement

Supply a full commit ID on all three calls. For the noise control, use the 12.9 commit itself. For the comparison, use the candidate commit and a fresh tag. Omitting `-CompareCommit` still runs the original 11.2 against 12.8 experiment.

```powershell
$pair = @{
    Tag = 'ReferencePair'
    CompareCommit = (git rev-parse 'v12.9^{}')
}
./Tests/ReturnNative/Run.ps1 @pair -Phase Prepare
./Tests/ReturnNative/Run.ps1 @pair -Phase Native
./Tests/ReturnNative/Run.ps1 @pair -Phase Report
```

The [original benchmark](../Tests/ReturnNative/README.md) uses 112 and 128 as fixed arm identifiers. In comparison mode those columns mean 12.9 and the requested candidate. Read the actual revisions from `Saved/ReturnNative/<tag>/Bin/Build.json`. Each independent DLL comes from a Git export. The [export helper](../Tests/NativeExport.ps1) selects the native folder from each Git tree. In the temporary export a one-line forwarding include lets the frozen 12.9 adapter read the current source without moving it.

Run alone on an idle powered machine. Retain the 12.9 threshold from the [two earlier runs](Data/12.9/). Investigate any paired median increase above 20% over eight alternating rounds per rule and seed. Keep maxima and both orders. A single slow sample warrants inspection even when typical costs agree. Compare the job's peak working set and private bytes separately. The clock seek includes copying and replay. These measures cannot establish a frame rate.

### Baseline variability

The [12.9 self-comparison](Data/13.0/Native.csv) ran 192 measured arms on a Ryzen 7 7735HS under Windows 10.0.26300. The first attempt had no detected overlap or power change. Peak working set was 246,890,496 bytes and maximum sampled private memory was 242,188,288 bytes for the combined process.

In the [paired summary](Data/13.0/Summary.csv), the largest median increases were 1.49% for raw simulation, 1.86% with history, 5.89% for p95 tick time and 14.81% for p99. Four maximum-tick comparisons exceeded 20% despite identical source. The largest was 72.04% in Body study at 91932. Preserve these observations and check repeatability before attributing a peak to a change. Recalculate with `node Tests/ReturnNative/Check.cjs report Notes/Data/13.0/Native.csv`.

## Rerun a study

Use `node Tests/ProbeSites.cjs` to check the named observation sites and guarded hooks in the active tree. Run the actual study as well. The site checker cannot tell whether a measurement moved across an update. For example, compare `./Tests/TasteCore/Run.ps1` with `./Tests/TasteCore/Run.ps1 -Frozen`. Each checks the same six endpoints. Run `./Tests/ShelterTiming/Run.ps1 -Mode Historical` for the original 97 rows.

Export helpers choose the folder present at the requested commit. Earlier exports keep their original includes. Prepare new directories for a changed harness. Old seals describe the original run. For a release-specific live timing probe such as [ReturnLive](../Tests/ReturnLive/README.md), use its reviewed 12.9 checkout and package.

## Source-sensitive studies at 12.9

Recreate the inventory with Git, including mixed slash conventions and separate path components.

```powershell
git grep -ilw Bridge v12.9 -- . ':!Bridge'
git grep -ilE 'brain\.h|engine\.c|materials\.h|palm\.h|social\.h' v12.9 -- 'Tests/*.ps1' 'Tests/*.cjs'
git grep -inE 'Edit-Once|\.Replace\(|-replace |\.split\(|Add-Probe|Write-HabitSource' v12.9 -- Tests
```

The first search returns 252 files outside the old tree. They include 213 test files, 24 notes, seven scripts, four source files and one each for the workflow, content, project and root guide. Some hits are prose. Inspect each caller before changing paths.

| Dependency | What to check |
| --- | --- |
| Balance, Bonds, Cognition, Culture, Horizons, Transmission | Scratch copies change credit assignment, hidden capacity, inheritance or signal readings. Check both the original and intervention arms. |
| FoodCatalogue, HabitView, MealRecord | Read both learner and world code. Capture and review the same decisions, food identities and RNG state. |
| Adaptation, Continuity9, CrossingEvidence, FastForward, FlowEvidence, Footprint, Forecasts, LightMeals, MealAudit, MealCore, Practice, Settlement106, Social, TipOracle | Check insertion order around birth, movement, contact, food and social updates. Some probes stitch several source files together. |
| AttemptControls, Body, Growth, TipTrials | Include paths in scratch copies must resolve even when the real source tree moves. |
| Continuity, Intelligence, Performance97, Performance100, Performance107, FormsDelivery, ReturnLive, ReturnNative | Separate current checkouts from archive extracts. Preserve literal paths and statement anchors for code exported from earlier releases. |
| Audio and native build | Check Python imports, the three encoders, workflow, WAV hashes, public headers, Unreal includes and library build. |

An experiment that depends on a particular statement must fail if the expected site is absent or ambiguous. Keep instrumentation in test translation units and rerun its unmodified controls before accepting a change.
