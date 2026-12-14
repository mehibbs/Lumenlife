# Forms delivery checks

Use PowerShell 7.4+, Node.js, MSVC x64 and the Windows SDK. Run `./Tests/FormsDelivery/Run.ps1 -Phase Check` without a game package. It exercises synthetic reports and invalid samples, applies the observer hooks to an isolated source export, builds the C counters and compares rules 100 and 110 with a clean reference for 40 ticks. It launches no game and does no timing.

## Prepare the measurements

Choose a clean candidate with the Forms launch flag, the Shipping blueprint hash and the clock's blueprint getter. Use the packaged Windows directory built from that revision. Use a short fresh tag for each sequence. If the [native controls](../BlueprintPerformance/README.md) already prepared the matching endpoints, reuse their tag and skip the first two commands. The harness checks the native source revision, sealed reader and its independent endpoint checks.

```powershell
& "$CandidateRoot/Tests/BlueprintPerformance/Run.ps1" -Phase Prepare -Tag FormsNative
& "$CandidateRoot/Tests/BlueprintPerformance/Run.ps1" -Phase Endpoints -Tag FormsNative
$gate='./Tests/FormsDelivery/Run.ps1'
& $gate -Phase Seal -Tag FD1 -CandidateRoot $CandidateRoot -Windows $Windows -NativeTag FormsNative
& $gate -Phase LiveBuild -Tag FD1
& $gate -Phase Frames -Tag FD1
& $gate -Phase Live -Tag FD1
& $gate -Phase Report -Tag FD1
```

`-CandidateRoot` defaults to the harness checkout. `-Windows` points to the folder containing Engine and Lumenlife. An optional `-ShippingSHA256` pins the inner Shipping executable to a known value. Seal binds the observed executable and cook digests to the supplied candidate HEAD and native inputs. The operator supplies the build provenance. The manifest alone cannot establish which sources built a binary.

Use an exclusive idle Windows host with full process visibility. Only LiveBuild invokes Unreal. It compiles a separate Shipping executable using the candidate source, [existing decision counters](../Performance100/LiveTrace.h) and the [live observer](LiveProbe.inl). Use `-Engine` to override the UE 5.8 installation directory. The scratch package copies the production cook, Engine and runtime files, replacing only the inner executable. No recook or production staging update occurs.

Only Frames and Live launch games. They can run separately. Each starts a new output directory and retains failed attempts. Report reads the raw files offline. Results go under `Saved/FormsDelivery/<tag>` in the harness checkout. Keep the local seal, scratch package, raw folders and autosaves private. The summary CSVs and JSON omit local machine paths.

## What the measurements cover

- **Frames.** The same production binary runs Working Shore and Forms, with alternate first arms over four pairs in each of eight cells. Seas 91932 and 91638 each run at ¼×, 1×, 3× and 10×. Both start at 9,600, warm for 90 draws and capture 720 intervals at 1920 × 1080 offscreen with sound and vsync off. Expected quality scales are 100, 100, 87 and 75 percent. The reader checks reported population, tick, world, tide, rule, body, light and applicable blueprint hashes against native replay. History and RNG are native references unless also printed by Shipping. The four fixed endpoints are 9,654, 9,816, 10,248 and 11,760.
- **Live.** Ten separate 30-second processes and one sustained 300-second process start at tick 9,600 on 91638 with rule 110 at 10×. After 90 stationary draws the diagnostic leaves fixed-step mode. The normal stage advances and renders. Each window covers the requested duration on the engine, clamped and wall clocks. The sustained run keeps normal autosaves in its own ProofWorlds110. A native replay for each distinct end tick runs after the last launch. Each frame must match the tick, decision count and sequence, held count, population and random state. Start, warm and finish also check all component and history hashes. Clamps, recovered stalls, wall error and delivery misses remain visible. The tolerance is one tick against elapsed wall time and cumulative live steps at 160 ticks/s.
- **Retries.** The monitor checks for interference before launch, approximately once a second and after exit. It checks power source and plan at launch boundaries. An overlap repeats the entire affected pair or live window, up to three attempts. A process error, power change, missing record or invalid endpoint stops the run. Brief competing work and changing clock rates may escape detection.
- **Decision.** A median of four paired p95 changes above 10% or a live delivery miss returns a nonzero status after preserving the tables. Review the result and use a fresh tag for an independent repeat. A slow valid run is never replaced automatically. Free populations can diverge sharply, especially on 91932. Compare the matched native workloads before attributing a difference to the cost of the growth rule.

`Frames.csv` and `Frames-ms.csv` retain every fixed attempt. `Pairs.csv` and `Summary.csv` use complete clean pairs. `LiveSummary.csv` and `LiveStates.csv` include overlap flags. The stage reports are `Frames.json` and `Live.json`. `Report.json` combines the available stages and sets `complete` only when both are present. Corresponding hash tables identify the outputs.
