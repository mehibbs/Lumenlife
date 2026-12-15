# Lucky Thirteen · performance and code review

**The measurements support keeping the refactor.** We found no repeatable regression above the review thresholds. Busy Two Lights still fell short of 60 FPS, and occasional long ticks remain a risk. No simulation or rendering settings changed in response to these results.

The comparison used the original Windows packages of [12.9](Review129.md) and 13.7, after the learner, world, observer and study changes were complete. See the [executable and inventory hashes](Data/13.8/Builds.csv). These timings belong to those builds on one Ryzen 7 7735HS and RTX 4070 Laptop GPU. Run `node Tests/CheckRefactor.cjs` to audit the archived comparisons offline.

## Simulation, history and rewind

Two independent runs each compiled both Git exports under MSVC 14.44 with strict floating point. Each covered six live rules and seeds 91932 and 91638. A pair used identical work, reversing order across eight rounds. All **384 measured arms** matched the independent reference state and workload. Each 159-tick replay reconstructed a checkpoint, and the clock returned to the present.

Each range below covers 12 workloads. For each workload we took the median of the eight individual percentage changes. Positive values mean more time. The observer clock seek includes copying and reconstruction.

| Work | First run | Second run |
| --- | ---: | ---: |
| Raw ticks | −3.89 to +1.15% | −4.90 to −0.95% |
| Ticks with history | −3.33 to +1.78% | −4.66 to +0.60% |
| Snapshot copy | −1.63 to +5.91% | −3.57 to +12.16% |
| Replay 159 ticks | −2.81 to +4.01% | −4.30 to +0.81% |
| Clock seek | −8.19 to +4.48% | −5.64 to +0.73% |
| Tick p95 | −2.17 to +8.39% | −7.74 to +3.22% |
| Tick p99 | −14.32 to +47.89% | −10.00 to +22.37% |
| Slowest tick | −24.33 to +71.18% | −26.96 to +26.56% |

Seven p99 or maximum-tick changes exceeded 20%. None repeated for the same rule, seed and metric. For example, Wild at 91932 rose 47.89% at p99 on the first run and fell 2.05% on the second. [Comparing 12.9 with itself](Refactor.md#baseline-variability) also produced large spikes. Retain these outliers. Two repeats cannot rule out an intermittent slowdown.

Combined peak working set was 246,894,592 and 246,902,784 bytes. Both revisions share a process, so the totals cannot attribute memory to one revision. The compiled DLL code grew by 480 bytes. [First run](Data/13.8/NativeA.csv) · [Second run](Data/13.8/NativeB.csv) · [Pairs by order](Data/13.8/Paired.csv) · [Job receipts](Data/13.8/Jobs.csv) · [Code sections](Data/13.8/Sections.csv)

## Frame delivery

Four pairs per cell ran in AB, BA, AB, BA order. A is 12.9 and B is 13.7. FPS and p95 are medians of four launches for each arm. The change column uses the median of four paired p95 changes. For example, different pairs can determine the median of each arm, so dividing the two displayed medians gives a different result.

| Sea and seed | Speed | FPS A → B | p95 ms A → B | Paired p95 change |
| --- | --- | ---: | ---: | ---: |
| Two Lights 91638 | 1× | 57.75 → 57.58 | 24.30 → 24.58 | +1.05% |
| Two Lights 91932 | 1× | 67.65 → 67.45 | 22.48 → 22.62 | +0.78% |
| Wild 91638 | 1× | 62.73 → 62.52 | 25.10 → 25.02 | +0.27% |
| Wild 91932 | 1× | 81.62 → 81.52 | 14.16 → 14.04 | −0.42% |
| Two Lights 91638 | 10× | 57.42 → 57.32 | 21.46 → 21.78 | +0.19% |
| Wild 91638 | 10× | 73.30 → 73.23 | 18.71 → 18.65 | −0.48% |

Only quiet Wild met 16.67 ms at p95 in both versions. The new build had 5,324 intervals above 16.67 ms out of 17,280, compared with 5,278 before. Two [long frames](Data/13.8/Over33.csv) in quiet Wild took 48.77 and 39.39 ms, in opposite launch orders. Peak sampled resident memory rose from 1,802.03 to 1,818.15 MiB. Camera transforms were not verified. The busy Wild 10× control reports possible loss of the starting subject.

[Controls](Data/13.8/Controls.csv) · [Launches](Data/13.8/FrameRuns.csv) · [Paired changes](Data/13.8/Pairs.csv) · [Summary](Data/13.8/Frames.csv)

## Explorer

Each launch tested 23 views and measured 165 bounds against a 150,000-life fixture. There was zero drift across 2,640 samples. Paging p95 rose **10.85%** on the first four pairs, triggering a second set in the reverse order. The repeat rose **0.20%**. The first opening took about 30 ms and is a separate single sample per launch. These are CPU first-paint measurements, excluding display latency. Peak resident memory rose from 1,692.33 to 1,710.27 MiB. Short runs cannot test long-term memory growth.

[Explorer launches](Data/13.8/ExplorerRuns.csv) · [First pass and repeat](Data/13.8/Explorer.csv)

## Reproduce the comparison

Use the [native protocol](Refactor.md#repeat-the-native-measurement) twice with `git rev-parse 'v13.7^{}'` as the candidate. Check the two release IDs in the receipts. Keep the power plan fixed and run one job at a time. Both native runs and all 64 packaged launches exited cleanly without detected competition.

For packaged tests use the [12.9 frame method](../Tests/ReturnFrames/README.md) with the six cells above. Keep its original version seals intact. To compare a later package, start its inner Shipping executable directly. Give every launch a fresh, absolute `-UserDir`. For example, with `$exe` pointing to one inner executable and `$profile` a fresh folder, run busy Wild at normal speed.

```powershell
& $exe -RenderOffscreen -NoVSync -NoSound -NoSplash -ForceRes -ResX=1920 -ResY=1080 `
    -windowed -Unattended -NoCrashDialog -NoLoadingScreen -NoScreenMessages `
    -UseFixedTimeStep "-UserDir=$profile" -LumeBench -LumeLive `
    -LumeSeed=91638 -LumePace1
```

Wait for exit. Change the seed for quiet Wild, add `-LumeTaste` for Two Lights and replace the pace flag with `-LumePace10` for 10×. Leave quality automatic. After 90 warm draws, record 720 elapsed intervals. Check final tick 9816 or 11760, population range and available world checksums against Controls.csv. The native RNG and history columns are independent controls. Shipping does not export them.

For Explorer keep the display flags, omit the fixed timestep and replace the benchmark, seed and pace switches with `-LumeProof -LumeExplorer -LumeMeasure`. For each action take the 19th sorted time out of 20. A paired p95 increase strictly above 10% calls for a complete repeat in both orders. A second breach for the same metric holds the release.

## Remaining complexity

- [respond](../LumenCore/Core/brain.h) went from 186 physical lines to 40 and [step](../LumenCore/Core/engine.c) from 75 to 41, counting the signature through the closing brace. The work now lives in named phases. Keep the forecast, memory update and action draws in order. The internal headers still depend on a shared translation unit.
- [Stage tick](../Source/Lumenlife/Landfall.cpp) still spans 150 lines and [shoal drawing](../Source/Lumenlife/LumeShoal.cpp) 145. Splitting camera and input priority or changing crowd detail needs separate evidence. No rendering tuning was attempted.
- The study checks protect named sites, but generated code can still depend on local names and the Adaptation study widens the social input layout in scratch. Test its control arm whenever the declarations change.
- Follow up the slow single ticks, the two Wild frame spikes, longer memory use and the [earlier wall-clock stalls](Review129.md) separately. Fixed-step measurements cannot answer how much elapsed time a live sea loses during a stall.
