# Renderer repair comparison

Use the separate `RunRepair.ps1` entry point from the repository root.
Each tag creates a new directory in `Saved/ReturnFrames/Repairs`.
The original measurement folders and sealed runners stay untouched.
Use PowerShell 7.4 or newer and Node. The check uses synthetic captures.

```powershell
$run = './Tests/ReturnFrames/RunRepair.ps1'
& $run -Phase Check
```

## Exclusive slot

Use the same idle powered Windows host and measurement conditions as
[ReturnFrames](README.md). Prepare takes a reviewed build's full commit
and inner Shipping SHA-256 together. It checks the source tree, both
archive hashes and cooks, and builds the native reference. Only Measure
and Batch launch games. Keep the original 11.2 reader CSV for every tag.

```powershell
$repair = @{
    Candidate = $repairedWindows
    CandidateCommit = $repairedCommit
    CandidateSHA256 = $repairedShippingHash
    Taste = $tasteEndpoints
    Operator = 'bench'
}
& $run -Phase Prepare -Tag Gain -Baseline 12.9 -Prior $originalWindows -Cells '101-91638-10' @repair
& $run -Phase Batch -Tag Gain

& $run -Phase Prepare -Tag Fast112 -Baseline 11.2 -Prior $windows112 -TenOnly @repair
& $run -Phase Batch -Tag Fast112

& $run -Phase Prepare -Tag Normal128 -Baseline 12.8 -Prior $windows128 @repair
& $run -Phase Batch -Tag Normal128
```

For all speeds against 11.2 omit `-TenOnly` and use a fresh tag. The
11.2 schedules have 128 or 512 initial launches. The 12.8 control has
128 at 1×. Both retain the prior repeat and regression decisions.

The 12.9 baseline is pinned to `f53d4b3929b6b65edce7b179140dddc56ff57cef`.
Prepare seals a comma-separated list of direct comparison cells, defaulting
to `101-91638-10`. Batch runs **two full four-pair sets per cell** with
reversed starting orders. Measure runs the first set and Measure with
`-Repeat` runs the second. Either set can be resumed. The normal overlap,
recovery, digest and native endpoint checks apply to every pair.

`Gains.csv` and `Status.json` record the negative of the median paired
percentage change in frame time. Each set needs at least 5% improvement
in **both** mean and p95. Incomplete sets cannot pass. Check both sets,
absolute frame rates, slow clusters and the separate picture comparison
before drawing conclusions. The automatic orbit still has no pose or
subject telemetry.

The runtime guard permits only the four specified renderer files and
the stage's tier argument and reviewed reflection override. It compares
the rest of the production tree by Git object and checks sensitive lines
in the renderers. Source review and the build record still establish
the meaning of renderer changes and which archive came from the commit.
