# Live elapsed clock on 12.8 and the reviewed 12.9 renderers

Use PowerShell 7.4+, Node.js, MSVC x64 and the Windows SDK. Use a clean checkout containing this adapter, the annotated v12.8 tag and the selected commit. Place every export under a fresh short tag. The default remains 12.8. Use the original adapter at `d2cd343` for a session sealed at that commit.

```powershell
$test = './Tests/ReturnLive/Run.ps1'
& $test -Phase Check -Tag CPU1
& $test -Phase Prepare -Tag Live1 -Windows $CandidateWindows -Prior $PriorWindows
& $test -Phase Audit -Tag Live1
```

Check and Prepare use synthetic frame intervals on the real clock with the exported observer and native library. They exercise all seven playable rules on 71038 from 980 to 1020. A separate Two Lights case supplies a 375 ms stall and checks a proof autosave at 1045. Every rule is compared with an independent unmodified replay. These are functional tests. Audit rechecks the sealed files offline.

Supply the directories containing Engine and Lumenlife for the candidate and 11.2 Windows archives. Prepare checks both inner Shipping digests and fingerprints the candidate cook. It exports the selected Git commit under Saved/ReturnLive/Live1/Probe and seals it with the reader, file identities and launch plan. Only the exported copy receives observation hooks. The prior archive is an identity control.

For 12.9 choose one of these exact commit and inner Shipping SHA-256 pairs. The operator supplies archive provenance. The script checks the digest against both the reviewed value and the actual file.

| Candidate commit | Inner Shipping SHA-256 |
| --- | --- |
| `76d781be0d5aa4fac5026df4ff599759fbaae60c` | `6875FD326600D6329548B5BC1881DF796328239F12235B55B9AF500E8F9ECD08` |
| `d3adce706a2422ede54a078ce33731ad396197d8` | `7D451304E1DF6E50253C89DB98DB8B70D98D51B7F190D0596C4912CDA92C5977` |

```powershell
$revision = 'd3adce706a2422ede54a078ce33731ad396197d8'
$digest = '7D451304E1DF6E50253C89DB98DB8B70D98D51B7F190D0596C4912CDA92C5977'
& $test -Phase Check -Tag CPU2 -CandidateCommit $revision
& $test -Phase Prepare -Tag Live2 -CandidateCommit $revision -CandidateSHA256 $digest -Windows $CandidateWindows -Prior $PriorWindows
& $test -Phase Audit -Tag Live2
```

Runtime.json records the exact reviewed changes from 12.8 including project version, save schema, sibling proof and renderer files. The checks compare paths and Git blobs before applying hooks. Each 12.9 receipt carries the commit ID, and proof saves must use ProofWorlds129 and schema 129001. The schedule and seven native traces must match the original 12.8 controls byte for byte. Subsequent phases take the tag alone.

## Exclusive phases

Reserve the build slot for Build and a separate idle, powered machine with full process visibility for Live. Use the same checkout and tag throughout, replacing Live1 with Live2 for the second example. Build uses the existing Forms delivery helper, UBT Shipping and an isolated copy of the selected cook. Keep at least two processors visible to UE 5.8 during Build. Its helper queue can stall with single-processor affinity. Supply -Engine to override the UE 5.8 installation. The resulting diagnostic executable has its own hash. Record the machine owner, exclusions and any background work alongside Host.json.

```powershell
& $test -Phase Build -Tag Live1
& $test -Phase Live -Tag Live1
& $test -Phase Replay -Tag Live1
& $test -Phase Report -Tag Live1
```

Only Live starts games. Each process has a fresh user directory, 1920 × 1080, offscreen rendering, sound and VSync off, automatic quality, the normal live trial camera and inspection panel. After 90 stationary warm draws at tick 9600 the stage leaves fixed-step benchmarking and runs its normal live path. There is no scripted player input. The sustained pass includes normal autosaves. Field Guide questions remain on demand.

- Ten separate 30-second 10× windows cover 91638 under rules 2, 3, 4, 100, 101, 110 and 112 and 91932 under rules 3, 110 and 112.
- The eleventh process observes busy Two Lights in 91638 at 10× for 300 seconds.
- Three 30-second windows sample ¼×, 1× and 3× on 91638 under rule 112.

Each window reaches its duration on wall, raw engine and display clocks. The monitor retains overlapping attempts and retries an affected window at most twice. A failure or timeout requires inspection before continuing. Sampling can miss short overlaps. Keep all raw records private, including process inventories, paths and proof saves. Never replace a clean slow result.

## Interpretation

Replay runs the independent reader after every game has exited. It checks the opening, warm state, every frame and final state. The live counters observe completed decisions and encounter writes on the active context. The reader counts scheduled decisions from pre-movement actors, handles new founders and reads each completed tick's encounters from the native ring. It rejects an overwritten interval. Each frame carries cumulative counts and order-sensitive 32-bit checksums. Individual events remain in the native simulation. The reader verifies RNG, lives, held count, world, ecology, social, shore, blueprint, taste and history checksums where applicable. Both five-minute autosaves must match their own native ticks.

Report repeats the offline checks. LiveSummary.csv shows process order, attempts, clamps, recovery, engine and wall errors, fixed-step misses and actual ticks per second. LiveStates.csv and Autosaves.csv retain the checkpoints. At 10× the target is 160 ticks per wall second. The rounded one-tick test is reported alongside the earlier stricter unrounded one-tick gate. Any unrounded endpoint or step miss returns failure after preserving the tables. Diagnostic capture overhead is included. Fixed-draw Shipping performance, fast-forward and physical input response need separate measurements.
