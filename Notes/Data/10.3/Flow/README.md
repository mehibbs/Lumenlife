# Reading the flow evidence

Start with the [findings](../../../Flow.md) and [fixed protocol](Protocol.md). The natural sample contains 48 previously studied seas and the separate regression sea 709. It uses four rules in each sea. There are 196 trajectories, four cumulative checkpoints each, through 28,800 ticks at 16 Hz. Each sea has equal weight in the paired ecology comparisons. Repeated contacts and extra copies never increase that sample size.

## Reproduce

Use PowerShell 7 and Node.js 24 from the project root. The first command checks the published records offline. It needs neither a native build nor a simulation. The second needs the [Windows C++ tools](../../../Build.md) and runs small native and synthetic checks.

```powershell
./Tests/FlowEvidence/Run.ps1 -Phase Check
./Tests/FlowEvidence/Run.ps1 -Phase Fixtures
```

For a fresh reproduction run these steps in order. The [runner](../../../../Tests/FlowEvidence/Run.ps1) writes only under `Saved/Shore103F`. Start in a checkout with a fresh scratch folder. Each world writes five tables keyed by seed and rule. One worker is the default. Development and Repeat accept up to three. The optional parallelism changes only the order of independent processes.

```powershell
./Tests/FlowEvidence/Run.ps1 -Phase Build
./Tests/FlowEvidence/Run.ps1 -Phase First
./Tests/FlowEvidence/Run.ps1 -Phase Pilot
./Tests/FlowEvidence/Run.ps1 -Phase Development -Workers 3
./Tests/FlowEvidence/Run.ps1 -Phase Repeat -Workers 3
./Tests/FlowEvidence/Run.ps1 -Phase Follow
./Tests/FlowEvidence/Run.ps1 -Phase Report -Verify
```

First runs 709 under rule 103 and records the executable digest. Pilot completes 709 and runs 71001–71004. Development checks the pilot and adds 71005–71024. Repeat checks the first block and adds 71025–71048. Follow uses the ordinary native API without research counters to check the actual route for nine examples and all 77 stall runs. Report reads the saved raw observations. With `-Verify` it compares all ten tables to this archive, ignoring line-ending style. Check reads the five source tables, validates their relationships and regenerates the five aggregate tables. It cannot replace running the native steps to verify individual paths and supply.

The protocol was fixed at `37f2626` before the pilot. Native flow came from `151e6e9`. The pilot reader at `99caac0` allowed only the first five seeds. Revision `968c647` expanded the seed bound to 71048. All 100 pilot tables from the two executables matched byte for byte in separate folders. The original pilot counts once. The expanded executable ran both extensions unchanged. The survey uses MSVC C11, strict floating point and the historical active learner counters in a temporary copy. The observer records arrivals before drift and actual fertility debits at feeding. It never feeds those measurements to an animal.

## Records

All keys are native, one-based slots. A complete run identity includes the study, seed, rules and era. Join on these plus tick, light slot, birth, generation and reed slot, birth, revision and grab tick. The two replay modes have separate rows. Coordinates are native XY, angles are radians and costs are energy. An absent event tick or actor ID is zero. Birth tick zero is valid.

| Source | Reading a row |
| --- | --- |
| [Field](Field.csv) | One checkpoint. Includes all historical active counters, hashes, stock, depletion and exposure. The still rule makes no shallow-water query, so its zero shallow count describes queries only. `grip` and `carry` are actual debits including releases. The older `gripCost` and `loadCost` describe only still-held hauls. Both are already covered by total cost. `footprints` counts drift moves crossing a bilinear cell boundary. |
| [Contacts](Contacts.csv) | Each first obstruction under 103 or 10302 and each 16th consecutive stall on an unchanged pair. `first=1` enrols the light once. `eligible=1` requires rule 103 and the light in the preceding tick. `kind` is frozen before sensing. `reason` 2 means release by grip, 3 strain and 4 death. Missing release history has zero holder and effort. `changedPose` records whether the pose changed during the grip. Costs are for that whole grip, which can recur across rows. |
| [Cases](Cases.csv) | A matched pair. `on` retains the obstacle and `off` omits its effect on this light. `continuous` follows the eligibility window and `once` omits only the initial step. `masks` counts excluded steps, including steps that would have been clear. Each side records the first crossing, first interruption, last observed pre-feeding XY, expiry, intake and whether the eater was present in the prior state. `unequal` and `rng` give the first later supply and random-state differences in the full observed window. |
| [Supply](Supply.csv) | One seed and comparison. `matchedPrefix` counts matching allocations in order, including initial stock. Compare tick, ordinal, kind, slot, generation and position. No arrivals were rejected. `firstMismatch=0` means fully matched. `netChange` includes costs. |
| [Follow](Follow.csv) | Native hashes for the tick before and the tick of each selected contact or stall threshold. `lastStall` ends that consecutive run. `drift`, `push` and `grasp` give the first subsequent movement by current, held push and new grip respectively, including the observation tick. Traps are followed to intake, scheduled expiry or study end. Group by light identity before counting outcomes across repeated traps. |

The first interruption tick is in `onStop` or `offStop`. The corresponding flags combine era change (1), other obstacle (2), competing or limited contact (4), held displacement (8), regrip or changed reed key (16) and missing light (32). The first other reed slot is in `onOther` or `offOther`. A meal precedes that tick's held sweeps. A positive `retained` alone is geometric evidence. Require `clean` for full observation and matched supply through both resolutions, and `worked` for a changed pose with living release. `guestPaid` identifies intake by another animal from the common state. Only `benefit` passes every guest test.

Coordinates print to nine significant digits. The [scorer](../../../../Tests/FlowEvidence/Score.cjs) restores the original float before computing the downstream vector. `decimalOn` and `decimalOff` retain the sensitivity check using the printed values directly. Three crossings differed by one tick. For continuous omission in 71025 at 3969 and 71038 at 11759 the classifications agreed. In the one-tick test for 71020 at 23447 the omitted light crossed at 23521 versus 23522 observed. Direct decimal reading tied them at 23522. No meal or primary conclusion changed.

## Reductions

* [Outcomes](Outcomes.csv) gives rule 103 counts by sea, block and combined. Guest, timing and benefit columns concern clean retentions with a living release. Downstream losses include other histories and have a separate worked subset.
* [Movement](Movement.csv) totals exposure and stock at 30 minutes. `free` counts proposals without an obstacle and `sliding` counts contacts that still moved. `vetoed` includes boundary checks after contact and can overlap stalls.
* [Comparisons](Comparisons.csv) summarises the six contrasts. `matched` counts fully equal supply histories. Each net estimate and interval uses all pairs in its block. The adverse count includes every negative point margin, including uncertain ones.
* [Margins](Margins.csv) gives all 270 preservation tests. The [historical method](../../10.0/Field/Protocol.md) uses 10,000 paired resamples for continuous outcomes and separate exact discordance bounds for binary outcomes. A positive lower bound clears a margin and a negative upper bound shows harm. Intervals are individual. Check also reproduces all 45 [ordinary versus Working Shore margins](../../10.0/Field/Margins.csv) and checks rule 100 against 192 historical checkpoints and four [709 checkpoints](../../10.2/Attempts/States.csv).
* [Allocation](Allocation.csv) gives paired 30-minute estimates, intervals and directional counts. Rates use 100 animal-seconds. The local `Effects.csv` includes all four checkpoints. Missing rates withhold an estimate for the entire comparison.
