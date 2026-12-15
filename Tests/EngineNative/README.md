# Native engine checks

From the repository root on Windows x64 with the [build prerequisites](../../Notes/Build.md), run

```powershell
./Tests/EngineNative/Run.ps1 -Growth
```

The script builds the production DLL with `Simulate/Build.ps1 -NativeOnly`. It compiles a separate strict C11 core for the reference run and links the test executable to the DLL's import library. Each run writes into a fresh directory under `Saved/EngineNative`. The native build uses `Intermediate/Simulate`. No game profile, engine service or view is needed.

## Ordinary Wild controls

- **91932 and 91638** check the established world hashes at tick 9,600. At eight stops through tick 12,720, compare the full context, history, watch and every life against the independent uninterrupted run. Compare the complete checkpoint against single-call advancement. A new process loads tick 11,760 and repeats the last 960 ticks.
- **71029** checks the last survivor, the final death at tick 4,723, large step requests and a cold restart. The [archived Wild survey](../../Notes/Data/9.0/Field/Field.csv) supplies the first empty tick. The engine must stay there.
- **`-Growth`** adds a longer 91638 run through tick 132,032. It checks actual page growth, a suffix spanning pages, the recent chart ring, the first thinning of the long chart and exact continuation across it.

## Controlled fixtures

The fast checks include rejected lengths, invalid suffixes, a damaged controller memory and deliberately resealed inconsistencies. A rejected load must leave the previous sea available. The native checksum detects corruption. File authentication and publication belong to the engine host.

[Fixture.c](Fixture.c) adjusts counters, founder lifetimes and fertility on private copies. The tests insert synthetic closed life rows, then let the core admit real births over 200,000 records and a page boundary above 24 MiB. Separate clock jumps exercise chart thinning, seven days, 2²⁴ ticks, the two-billion-tick validity boundary and near-overflow event cursors. These fixtures establish boundary behaviour only.

## Limits of the native route

The engine alone steps the live context. The native runner stops at extinction and keeps the final scene readable. A zero `StepSea` result also covers a safe counter or buffer stop. Check `SeaExtinct` to distinguish the last death. A negative result signals failure.

This build retains all life rows in 1,024-row pages. Checkpoints and complete observations grow by 92 bytes per admission. Suffix requests omit older rows, so refresh from zero after deaths to update those rows. Signed buffer lengths, available memory, the core's signed counters and the 256 living slots still constrain the run. These checks leave the shared core ABI unchanged.
