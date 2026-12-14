# ReturnFrames

Compare identical rules in the archived 11.2 (A) and 12.8 (B) Windows
Shipping games. All output, including each launch's isolated user directory,
stays under `Saved/ReturnFrames/<tag>`. Keep these files private. Use
PowerShell 7.4 or newer and Node.js. From the checkout root, run the
static and synthetic checks with no game, compiler or native replay.

```powershell
$run = './Tests/ReturnFrames/Run.ps1'
& $run -Phase Check
```

## Optional 12.9 target

Use `Run129.ps1` with fresh tags for the 12.9 candidate. Continue using
`Run.ps1` for the original sealed 11.2 and 12.8 comparison. The two
entry points share the reader, launches, pair checks and thresholds.
Only Prepare accepts the 40-character candidate commit and 64-character
SHA-256 of its inner Shipping executable. Supply both from the same
reviewed build record. The runner verifies the requested Git objects
and archive hash independently. It cannot infer build provenance from
an executable alone.

```powershell
$target = './Tests/ReturnFrames/Run129.ps1'
& $target -Phase Check
$candidate = @{
    Candidate = $windows129
    CandidateCommit = $runtimeCommit
    CandidateSHA256 = $shippingHash
    Taste = $tasteEndpoints
    Operator = 'bench'
}
& $target -Phase Prepare -Tag Long112 -Baseline 11.2 -Prior $windows112 @candidate
& $target -Phase Batch -Tag Long112
& $target -Phase Prepare -Tag Long128 -Baseline 12.8 -Prior $windows128 @candidate
& $target -Phase Batch -Tag Long128
```

The first tag schedules the full 512 launches. The second schedules
only 1× across all eight rules and both seeds, 128 launches. To start
with Two Lights and Wild only, use `-Phase Measure -Priority` on either
tag. Batch resumes the remaining pairs and any required repeats.
Report, Recover, Noise and round selection work as below.

The candidate must descend from the 12.8 commit and match its native,
renderer, Landfall, assets and other runtime inputs. Only the exact
12.9 title, version, guide schema, save namespace and reviewed Siblings
proof are admitted. Prepare seals the runtime manifest, both revisions,
both Shipping hashes, cooks, baseline and adapter inputs. Each resume
rechecks the target against this seal before reading the queue.

## Run in an exclusive slot

Use a clean checkout on an idle, plugged-in Windows host. Record the
operator locally with an alias. Stop builds, scans, capture, publication
and other measurements. The mutex and once-per-second process checks
cannot detect every short job. Supply the two Windows archive directories
and the existing 11.2 native reader's Endpoints.csv. Prepare checks the
pinned digests, records hardware, driver, power and cook, then builds and
runs the untimed MSVC reference before any game opens.

```powershell
$tag = 'Frames01'
& $run -Phase Prepare -Tag $tag -Prior $olderWindows -Candidate $newerWindows -Taste $tasteEndpoints -Operator bench
& $run -Phase Batch -Tag $tag
```

Batch runs the remaining matrix and one reversed four-round repeat of
each flagged cell unattended. Rerun the same command to resume. For a
smaller reservation, choose any one of the following commands. Measure
runs only the first comparison unless given `-Repeat`. Round numbers are
1 through 4. A cell is rule, seed and speed joined by hyphens.

```powershell
& $run -Phase Measure -Tag $tag -Priority
& $run -Phase Measure -Tag $tag -Round 1
& $run -Phase Measure -Tag $tag -Repeat
& $run -Phase Measure -Tag $tag -Repeat -Cells '112-91638-1,3-91932-1'
& $run -Phase Report -Tag $tag
& $run -Phase Report -Tag $tag -Equivalent $laterWindows
```

The last command records equivalence only when both the later Shipping
executable and cook equal B. A changed runtime needs its own comparison.
Report alone rechecks sealed inputs and raw evidence without launching.
Every measurement invocation also checks host, power, both packages and
their cooks before and after the queue.

## What is measured

The first four cells are Two Lights and Wild at 1×, busy 91638 then
quiet 91932. Complete 1× before ¼×, 3× and 10×. The eight rules are
Reference (1), Shore (2), Wild (3), Social (4), Working (100), Load
(101), Blueprint (110) and Taste (112). Each cell alternates AB and BA
for four clean pairs. That gives 256 pairs or 512 launches before retries
and repeats. Both arms use the official live benchmark, offscreen at
1920 × 1080, Auto 100/100/87/75%, with no sound or vsync.

The stage advances each draw by a fixed 1/60 second at the selected
speed. It warms for 90 draws from tick 9600, then saves 720 real elapsed
intervals from the platform timer. Expected ticks are 9654, 9816, 10248
and 11760. The reader compares uninterrupted history with a separate
DLL's 810 draws, validates all shared historical endpoints and predicts
the initial selection and first loss. Each Shipping result must match
the population range, speed, profile, tick, world, tide and available
extension hashes. The packages omit RNG and history hashes. Fields
prefixed with native describe the reference only.

**Camera limitation.** Both arms request Unreal's `-UseFixedTimeStep`
so that the automatic shot gets a constant time input independent of
rendering cost. The stage still times intervals with
`FPlatformTime::Seconds()`. The shipping games expose no locked pose,
subject override or camera telemetry for this benchmark. They choose
the same opening body by land and energy. After a loss 11.2 can follow
a successor while 12.8 holds the view. Check `subjectRisk` and treat
fixed-lens equality as unverified in every cell. This test cannot stand
in for a steady-lens review or a live 10× clock test.

## Recovery and results

Each attempt gets a fresh directory. Raw digests, order, ambient process
names, power, memory observations and rejection reasons stay with the
attempt. Overlap repeats the entire pair in its scheduled order and adds
a reverse comparison. The latter is marked `reverse=1` and reported
separately from the four planned pairs. Three unsuccessful attempts stop
the queue. Resolve the cause and retain that session for review. A process
failure stops immediately. Resume after diagnosis. A mismatched endpoint
or changed evidence blocks reporting and further launches.

Inspect any open attempt and confirm the process is gone before Recover.
It can retain a partial attempt with a reason. Two complete arms are
checked normally. Noise records an external contaminant discovered after
a pair closed. Supply its exact directory name, before starting a repeat
for that cell. Never exclude a valid slow run.

```powershell
& $run -Phase Recover -Tag $tag -Pair $openAttempt -Reason $interruption
& $run -Phase Noise -Tag $tag -Pair $affectedAttempt -Reason $competingJob
```

- `Status.json` lists incomplete cells, repeats, holds, 1× runs below
  60 FPS, subject risks and stopped jobs. `Queue.json` is regenerated.
- `Attempts.csv` includes failures. `Frames.csv` and `Frames-ms.csv`
  preserve each valid capture, including rejected observations.
  `Clusters.csv` gives every maximal contiguous run above 16.67 ms,
  including singletons, with zero-based inclusive bounds.
- `Pairs.csv` compares B against A. `Summary.csv` includes complete
  four-round cells only. Times are milliseconds. Per-arm FPS, mean and
  percentiles are medians across runs. Tail counts and the fraction
  `slowShare` use all 2880 intervals. The 33.333 ms threshold uses the
  unrounded Shipping counter. The others use four-decimal CSV samples.
- As in 11.2, compare the median of the four individual p95 percentage
  changes. A rise strictly above 10% schedules a repeat in both orders.
  A second breach is a hold. Inspect absolute misses regardless of that
  result. Completion of a command makes no release decision.
