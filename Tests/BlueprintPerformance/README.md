# Native and launch controls

Run from a Git checkout with PowerShell 7, MSVC x64, a Windows SDK, Node.js and the
v10.6 commit available locally. The first two commands use no timers.

```powershell
./Tests/BlueprintPerformance/Run.ps1 -Tag Forms -Phase Prepare
./Tests/BlueprintPerformance/Run.ps1 -Tag Forms -Phase Endpoints
```

Each new tag creates `Saved/BlueprintPerformance/<Tag>`. The native reader uses
the candidate export at preparation. Do not run it beside a measured launch.
The two DLLs use the same MSVC settings and independent native state. The
preparation step checks archive access, 159-tick reconstruction, both orders
of every pair, a loaded and a detached input, the launch schedule and a short
decision trace. Its `Smoke*.csv` files have zero counter values.

## Fixed-step reference

`Endpoints.csv` at the tag root has 40 rows. Each of 91932 and 91638 has
Ordinary, Social, Working, Load and Blueprint at 0.25, 1, 3 and 10. Key by
`seed/mode/speed`. Blueprint is rule 110, selected with `-LumeEndlessForms`.
Use the 32 historical endpoints unchanged. Compare the extra blueprint hash
reported after the shore hashes for rule 110. The history column is the native
observer hash, available for a probe that also reads the history.

```text
seed,mode,speed,tick,min,max,rng,world,tide,memory,rules,body,lights,blueprint,history
```

The reader checks all context and history bytes of one uninterrupted pass
against independently compiled frame-by-frame playback. The DLL advances by
accumulating the engine's 1/60 float step at each rate. The other pass indexes
the per-tick population using integer quarters of speed. Both include all 90
warm draws and take the range over draws 91 through 810. The endpoints are
9,654, 9,816, 10,248 and 11,760. The offline check requires the 32 archived
10.7 results and [eight growth results](Blueprint.csv).

For a Shipping comparison, use four pairs per speed and seed in alternating
order. Compare 3, 4, 100 and 101 with their v10.6 equivalents. Compare rule
110 with rule 100 in the candidate, keeping the extra state hash and report
suffix specific to 110. Check the actual executable, cook, launch flags,
720 frame intervals and allowed render scales independently. Retain complete
overlapping pairs and replace both orders of the affected comparison as in
the [10.7 review](../../Notes/Review107.md). Investigate a paired p95 rise
above 10% on equal rules separately from a free ecology difference. In
particular, at 10× on 91932 the population range changes from 3–7 under
rule 100 to 38–66 under rule 110.

## Live reference

After a 10× live probe, use its actual final tick. The command below illustrates
a run ending at exactly 30 seconds of simulation delivery. It writes
`Live-91638-110-14400.csv` at the tag root.

```powershell
./Tests/BlueprintPerformance/Run.ps1 -Tag Forms -Phase Live -Last 14400
```

For use by a launch checker, the equivalent reader in the same tag is
`Bin/Reader110.exe 91638 110 9600 14400`. Its stdout is CSV. Check its exit
code before consuming data. Use `709 110 9600 116080` for the separate four-stop
save and restore control. Other rules retain their 10.x reader.

```text
tick,pop,lives,rng,decisions,sequence,held,hauls,effects,example,world,tide,memory,rules,body,lights,blueprint,history
```

Live rows cover every tick from 9600 through the requested tick inclusive.
The eight hashes after `example` are filled at the first and last rows only.
Compare decisions, sequence, held count, RNG and population at every frame's
tick. The trace starts with zero decisions and sequence 2166136261 at 9600.
The readback control emits full hashes at 9600, 115199, 115200 and 116080.

The reader uses due decisions before movement in native slot order, observes
hauls on a separate copy and checks the result against uninterrupted history.
After a replacement it uses the new founders' first decision counts. Confirm
elapsed delivery separately against 160 ticks/s to within a tick, alongside
clamps and the ordered decision digest. At exactly tick 14,400 on 91638 the
expected count is 39,703 and the sequence is 4,220,497,559. A real launch
can finish later. Pass that actual tick to the reader, including for a
five-minute run. Use `-Seed 709 -Last 116080` with the Live phase for readback.

## Native measurement

Use an idle Windows host with full process visibility. Keep the same tag
through the sequence. Only the Native phase measures. The Report phase
checks the existing records and does not launch the simulation.

```powershell
./Tests/BlueprintPerformance/Run.ps1 -Tag Forms -Phase Native
./Tests/BlueprintPerformance/Run.ps1 -Tag Forms -Phase Report
node Tests/BlueprintPerformance/Check.cjs Saved/BlueprintPerformance/Forms Native
```

The runner checks the harness and binary hashes, sampling other processes
around each job and approximately once per second while it runs. It retains
all attempts, stopping after three contaminated attempts, an invalid result,
a process error or a power-plan change. Preserve the tag directory. The
monitor cannot detect every short process or thermal change. Process peaks
include both DLLs, reference states and test buffers. Use the recorded world,
context, history, stamp and 32-stamp payloads for the native allocation costs.

| Cell | First arm | Second arm |
| --- | --- | --- |
| 0–3 | v10.6, rules 3, 4, 100, 101 respectively | Candidate, same rule |
| 4 | 100 | 11001, fixed |
| 5 | 11001, fixed | 11002, inert marker |
| 6 | 11002, inert marker | 110, active |
| 7 | 100 | 110, active |

`Windows.csv` covers both historical workloads. After one untimed round
there are eight rounds of 2,160 ticks from 9,600. Reverse arm order every
round and across seeds. Alternate raw and history batches with eight of
each on 91932 and two of each on 91638. Separate single history steps
give the tail quantiles. Copy at 11,520 and continue that copy through
11,679. Every endpoint must match all expected bytes. Body and held ticks
count the completed poses. The nonzero column counts body-ticks with a
nonzero instruction, including markers. Decisions count actions due before
movement. Free runs in cells 6 and 7 include population and behaviour changes.

`Poses.csv` uses the first six naturally loaded inputs from 9,600 in 91638,
both intact and detached. A detached copy clears ownership, slip and torque
but permits a new pickup. For cells 6 and 7 the active population supplies
both arms. The marker copy has identical instructions with expression disabled.
The 100 copy clears the extension. Cell 5 already shares an entire physical
trajectory and is omitted here. Warm each pose once, then use eight rounds
of reversed paired steps with two and four cycles. Subtract the empty call
brackets from each total. Copies, warming the working data and byte checks
stay outside those brackets. The report shows the minimum, median and maximum
paired percentage changes and flags medians over 20% for investigation.
The rounds revisit two particular trajectories and do not estimate a general
effect across seas.
