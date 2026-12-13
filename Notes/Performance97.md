# Performance review of The First Neighbours

**Keep the verified v9.6 runtime.** The main cost at busy 10× was game-thread work, including about 5 ms to build and submit the animals each frame. The live clock sustained 160 ticks/s in all four measured windows. Two of four fixed-step busy social passes fell short. Three of eight comparisons missed the 10% target for the 95th percentile of frame time. Reusing a colour buffer gave no reliable improvement.

The source, main at review time and v9.6 all resolved to `8f6066727453fadafd19b49851cded71faad0198`. The [live measurements](Data/9.7/Modes.csv) use the preserved Win64 Shipping executable, SHA-256 `296d42d5dc3aa7a038fa52bf823f3693fd3efcbe1b0be0fd8a1c299a597d33d9`. Both modes run in that executable. Switching rules can change population, focus and camera path. These are player workloads. They cannot isolate the cost of remembering one neighbour.

## Live play

Each pair starts an ordinary and a Second Nature world from the same seed. Quiet Sea 91932 has six animals during the slow pass. Busy Sea 91638 has 60–65. The test advances from tick 9,600, warms up for 90 frames, then records 720 frame intervals. At 1920 × 1080 offscreen with VSync and sound disabled, automatic internal resolution was 100% at ¼× and 1×, 87% at 3× and 75% at 10×. Each draw advances the simulation at its chosen speed for a fixed 1/60 second. The camera still responds to real elapsed time. Each timed window represents 12 seconds at that cadence. Its wall duration varies.

We ran the ordinary mode first for the quiet sea and second for the busy sea, reversing both orders each round. The table gives medians of four run summaries in milliseconds. Slow counts sum the [intervals above 33 ms](Data/9.7/Modes-ms.csv) across 2,880 frames per row. Each change is the median of the four within-pair percentage changes in p95. Negative would mean a faster social pass.

| Sea | Rate | Rules | Mean | p50 | p95 | p99 | Slow | Paired p95 change |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Quiet | ¼× | Ordinary | 10.97 | 10.88 | 12.71 | 13.77 | 1 | |
| | | Social | 13.02 | 13.08 | 14.14 | 14.73 | 0 | **+11.14%** |
| Busy | ¼× | Ordinary | 17.05 | 17.04 | 21.31 | 27.23 | 0 | |
| | | Social | 18.57 | 18.50 | 25.77 | 30.60 | 2 | **+20.54%** |
| Quiet | 1× | Ordinary | 11.62 | 11.45 | 13.43 | 14.34 | 0 | |
| | | Social | 13.09 | 13.12 | 14.35 | 15.03 | 0 | +6.29% |
| Busy | 1× | Ordinary | 16.12 | 15.07 | 24.94 | 28.10 | 2 | |
| | | Social | 18.57 | 17.38 | 28.06 | 31.26 | 10 | **+11.96%** |
| Quiet | 3× | Ordinary | 10.85 | 10.74 | 12.69 | 13.82 | 0 | |
| | | Social | 10.92 | 10.84 | 12.79 | 13.79 | 0 | +0.91% |
| Busy | 3× | Ordinary | 15.03 | 14.23 | 21.31 | 23.52 | 0 | |
| | | Social | 15.84 | 15.72 | 22.16 | 24.63 | 0 | +3.90% |
| Quiet | 10× | Ordinary | 10.00 | 9.77 | 12.39 | 14.39 | 0 | |
| | | Social | 10.55 | 10.32 | 13.36 | 16.94 | 0 | +8.28% |
| Busy | 10× | Ordinary | 14.87 | 14.96 | 20.35 | 22.02 | 0 | |
| | | Social | 16.73 | 17.12 | 21.68 | 23.02 | 0 | +6.56% |

The [9.0 results](Data/9.0/Timing.csv) missed at quiet ¼× (+12.2%), busy ¼× (+15.5%) and quiet 3× (+15.1%). Both ¼× effects recurred in all four pairs, ranging from +10.11 to +18.20% and +15.78 to +23.92%. Quiet 3× ranged from +0.16 to +1.65%. Busy 1× now crossed the threshold in three pairs (+9.03 to +15.38%). Quiet 1× crossed once. Using ratios of median p95s changes none of the eight decisions. The earlier study had only one pair per cell and used an 8.3 control above ¼×. It cannot establish a version regression.

All 64 runs matched independent native final tick, world, tide and social checksums. Population range, quality and endpoints also matched all 16 archived references. Of 46,080 intervals, 15 exceeded 33 ms and 13 exceeded the game's 33.333 ms threshold. Windows peak working set across launches ranged from 1,474 to 1,901 MiB. Sampled private bytes ranged from 3,449 to 4,248 MiB at their per-launch maxima. These include startup and exclude dedicated GPU memory.

### Does 10× keep up?

At 16 ticks per simulated second the target is **160 ticks per wall second**. The fixed workload measures how fast the machine completes 1,920 ticks after warm-up. Dividing by the measured interval sum gives 266.42–268.24 ticks/s ordinary and 250.39–255.31 social in quiet water, 177.15–180.29 ordinary and **158.16–160.52 social** in busy water. Two busy social runs came up short. All finished at tick 11,760. This test demands 60 fps for the target even though normal play can take a different number of simulation steps per frame.

The separate instrumented Shipping build below ran the live clock in the busy sea. It took 1,369 and 1,401 ordinary ticks in 8.551 and 8.751 seconds, and 1,747 and 1,744 social ticks in 10.918 and 10.892 seconds. That is **160.006–160.115 ticks/s**, consistent with 160 after whole-tick rounding and timing boundaries. Each pass checked the tick delta against the sum of actual game time, allowing one tick of rounding. Replaying to the four different end ticks reproduced all checksums. These short live windows passed. They cannot guarantee sustained performance under heavier loads.

## Engine breakdown

The [timing probe](../Tests/Performance97/Probe.inl) uses the preserved cook and a fresh library compiled from the reviewed source, with timing code inserted into a separate Shipping target. It runs ordinary then social, then social then ordinary with the mixer enabled and hardware output muted. The [diagnostic records](Data/9.7/Frames.csv) give means and percentiles for each counter. Below are medians of two means, in ms. The engine publishes game, render, render hardware interface (RHI) and GPU times asynchronously. They overlap and can describe different frames. Advance is a game-thread subset including simulation, history, interpolation and focus handling. The frame column measures elapsed time between stage tick completions. The first five views use the fixed step. The live pass uses the normal elapsed-time branch of the game clock. All six use 90 warm frames and 720 timed intervals.

| Scene | Rules | Frame | Game | Render | RHI | GPU | Advance |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Quiet ¼× | Ordinary | 11.27 | 7.57 | 9.83 | 2.68 | 10.67 | 0.05 |
| | Social | 11.59 | 8.80 | 11.59 | 1.32 | 10.19 | 0.05 |
| Busy ¼× | Ordinary | 14.91 | 12.42 | 14.72 | 1.39 | 9.63 | 0.08 |
| | Social | 16.58 | 14.48 | 16.11 | 1.44 | 10.40 | 0.08 |
| Busy 1× | Ordinary | 13.68 | 12.02 | 13.12 | 1.44 | 9.78 | 0.21 |
| | Social | 16.92 | 16.46 | 14.31 | 1.60 | 10.35 | 0.20 |
| Quiet 3× | Ordinary | 9.71 | 8.05 | 9.63 | 1.44 | 8.71 | 0.33 |
| | Social | 10.30 | 8.62 | 10.28 | 1.51 | 8.45 | 0.37 |
| Busy 10× fixed | Ordinary | 13.50 | 13.37 | 9.25 | 1.61 | 7.44 | 0.75 |
| | Social | 15.86 | 15.71 | 8.90 | 1.67 | 7.22 | 0.82 |
| Busy 10× live | Ordinary | 12.02 | 11.67 | 9.72 | 1.54 | 7.38 | 0.70 |
| | Social | 15.15 | 15.02 | 8.70 | 1.56 | 7.11 | 0.76 |

The busy 10× frame cost tracks the game thread. The ¼× scenes leave less room on the graphics side. One substantial discrepancy remains visible. In the first scene of the diagnostic sequence, ordinary quiet ¼× had 18 and 22 frames above 33 ms, with RHI p99 of 39.87 and 35.20 ms. The social runs had none. The preserved executable recorded only one slow frame across all four ordinary passes. Both diagnostic launches were clear of sampled competing jobs. We retained these tails and kept the two executable series separate. First-use work, camera movement, clock variation and instrumentation are possible contributors. This experiment cannot assign a cause.

**Sound.** The [independent mixer comparison](Data/9.7/Mixer.csv) returned to the preserved executable. At busy 10× we compared `-NoSound` with `-MuteAudio` in both orders for each mode. The two paired changes in p95 were +0.38 and −0.08 ms ordinary, −0.13 and −1.20 ms social. [No interval](Data/9.7/Mixer-ms.csv) exceeded 33 ms. The game-thread contact and sound update averaged 0.0026–0.0034 ms in the fast and live diagnostic passes. This excludes the mixer thread. Whole-frame on/off pairs provide no evidence of a consistent penalty. They cannot measure the isolated cost of mixing, or establish that enabling audio speeds up play. The faster controls here also show why comparisons must stay within pairs.

### Where the game thread spends time

A second diagnostic build sampled [four parts of game-thread drawing](Data/9.7/Draw-stages.csv) at busy 10× in two reversed pairs without sound. The animal build column includes sorting, animation, lighting and vertex generation. Upload includes mesh section submission on the game thread. Habitat covers the coast and water, and works covers the material pieces. Times below are means in ms per frame.

| Mode and order | Animal build | Upload | Habitat | Works | Whole frame | Frames rebuilding a section |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ordinary first | 2.33 | 2.45 | 2.44 | 0.85 | 13.82 | 529 |
| Social second | 2.38 | 2.69 | 2.33 | 1.01 | 15.36 | 637 |
| Social first | 2.42 | 2.76 | 2.39 | 1.04 | 15.70 | 637 |
| Ordinary second | 2.26 | 2.48 | 2.42 | 0.82 | 13.67 | 529 |

All 36 frames in the slowest 5% of each pass recreated at least one animal mesh section. This is common even outside the tail. Drawing the animals during that slowest 5% averaged 6.39–7.46 ms versus 4.74–5.18 ms overall. Changed grid layouts require new indices. Reusing a section on vertex count alone could connect the wrong triangles. The [frame intervals](Data/9.7/Draw-ms.csv) include other engine work and waits. The four timers do not explain the entire gap.

**Rejected experiment.** Unreal's linear-colour wrapper allocates temporary packed colours at submission. We tested reusing a per-layer buffer after opacity adjustments, retaining the same `ToFColor(false)` operation, geometry and quality. This [test-only switch](../Tests/Performance97/ReuseHooks.ps1) ran in a single scratch binary. We chose a minimum 5% improvement in both mean and p95 frame time in both modes before considering a broader retest.

| Busy 10× comparison | Ordinary mean | Ordinary p95 | Social mean | Social p95 |
| --- | ---: | ---: | ---: | ---: |
| [First two pairs per mode](Data/9.7/Reuse.csv) | +0.53% | +2.00% | −6.16% | −3.62% |
| [Both orders repeated](Data/9.7/Repeat/Reuse.csv) | −19.57% | −11.06% | −1.12% | −1.03% |

These are median within-pair changes. The first reversed social pair slowed abruptly, with 460 frames over 33 ms across both arms. We repeated the entire comparison once. That block also slowed in its second round, with 176 slow ordinary and 586 slow social frames. On the repeat, even the ordinary control's habitat time rose from 2.41 to 4.10 ms, outside the changed code. No sampled job explains these shifts. Both blocks and every slow pass remain in the data. The apparent ordinary improvement in the repeat is confounded by this change in conditions. Neither block met the criterion. We stopped here without integrating the experiment or claiming image parity for the discarded path.

## Native ticks

[Eight alternating rounds](Data/9.7/Plain97.csv) use the same 2,160 ticks after tick 9,600 for every arm, following one untimed round. Each pass starts from the saved in-memory state. Raw and history batches alternate which goes first, with eight repetitions per quiet estimate and two per busy estimate. A separate pass times individual history ticks, copies the context and history at tick 11,520, then replays 159 ticks on the copy. It checks byte equality of the context and history against uninterrupted play. Final world, tide and memory hashes match the original benchmarks, and both native binaries have identical final RNG states. Values are medians in **microseconds** except the last column.

| Sea | Rules | Raw / tick | With history | p50 | p95 | p99 | Copy | Replay 159 (ms) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Quiet | Ordinary | 8.90 | 8.89 | 8.40 | 14.90 | 23.60 | 183 | 1.27 |
| Quiet | Social | 8.75 | 8.77 | 8.20 | 16.65 | 20.25 | 184 | 1.22 |
| Busy | Ordinary | 69.60 | 69.55 | 67.95 | 96.65 | 124.40 | 157 | 9.28 |
| Busy | Social | 72.36 | 72.94 | 71.30 | 95.00 | 145.95 | 158 | 10.39 |

Busy raw time increased by a median 3.95% within pairs (+0.87 to +5.61%). Quiet changed by −2.15% (−4.86 to +0.90%). Both were within the 20% target. The small differences between batch medians leave the incremental cost of history poorly resolved. The history path includes event and score recording. Runtime ledger allocation and the checkpoint ring were measured in the game.

[A separate instrumented copy](Data/9.7/Profile97.csv) timed the sensing grid, per-decision sensory read, controller response including learning, and the contact loop including trail updates. In busy ordinary water those phases took 0.29, 7.82, 29.06 and 4.53 µs per tick. In busy social water they took 0.29, 8.94, 29.58 and 4.86 µs. The corresponding quiet responses took 2.79 and 2.75 µs. Counts were 19,899 versus 19,780 decisions busy and 1,728 versus 1,671 quiet. Timer overhead stays in the phase estimates. Movement, material handling, physiology and other work are outside those four timers. At the busy social median, 160 raw ticks take about 11.6 ms **per second**.

## Observation, replay and saves

The timing target uses 90 warm frames followed by 1,170 samples covering the wild opening of Sea 709, and 90 plus 240 for fixed 10× draws after a two-hour restore. Each paused observer has 30 warm frames and 120 measured frames, after opening or finishing readback. The following are medians of run p95s in ms. The [complete counters](Data/9.7/Frames.csv) include means, p50, p99 and slow counts. No measured interval in this table exceeded 33 ms. A zero advance or sound row can mean the timed call is outside that view's path. For example, menus can return after a separate sound update.

| View | Ordinary | Social |
| --- | ---: | ---: |
| Opening to tick 277 | 15.62 | 16.18 |
| Two-hour sea, fixed 10× | 19.35 | 19.27 |
| Family at 200% | 10.99 | 10.83 |
| Siblings at 200% | 10.87 | 10.89 |
| Light history comparison | 10.69 | 11.23 |
| Places route | 10.69 | 11.38 |
| Place history | 10.61 | 11.18 |
| Encounter history at 200% | — | 11.08 |

**Opening a view can be slower than keeping it open.** The [operation timings](Data/9.7/Operations.csv) include about 467 and 458 ms elapsed for the map to become ready, across multiple frames. The two documented shelter examples differ, ordinary 71003 at 12,584 and social 71028 at 9,720. Opening history from that map took about 0.25 ms. In social Sea 709 at 1,744 the memory card took 1.67 ms and requesting encounters synchronously took 50.78 ms. Opening the family at 9,600 took 1.68 and 1.55 ms. The sibling comparison used the explorer model directly after selecting a child. These timings exclude first paint except the map readiness interval, which includes intervening draws. Observer checks preserve run identity, cursor, focus and hashes.

**Save and restore.** Sea 709 advanced to ticks 9,600, 28,800 and 115,200. Each of four sessions wrote two real isolated saves and restored them by the normal checked replay. The table gives the median of the two runs per mode in ms. Restoring verifies the reconstructed snapshot against the saved one before replacement. It repeats the history from the seed, which accounts for most of the growth. Export includes encoding and file operations. Neither operation is in the steady frame distributions.

| Sea age | Save ordinary | Save social | Restore ordinary | Restore social |
| --- | ---: | ---: | ---: | ---: |
| 10 minutes | 41.11 | 42.07 | 353 | 321 |
| 2 hours | 39.42 | 40.36 | 5,501 | 5,610 |

Seeking to 115,199 requires 159 ticks after a checkpoint. Eight warm rewinds per launch including picture reconstruction took a median 8.11 ms ordinary and 8.06 ms social. Each returned to the identical live state. The 31 distinct [native endpoints](Data/9.7/Endpoints.csv) cover the full diagnostic sequence including the two-hour state and its continuation to 116,080.

**Memory.** The actual rewind arrays and history payload grew from 2.76 MiB to 88.14 MiB and stayed there from ten minutes to two hours. Life counts grew from 121 to 1,559 and 111 to 1,596. Ledger allocation grew from 90,144 to 180,256 bytes in both modes. Portrait capacity after the ten-minute restore grew from 78,248 bytes ordinary and 77,992 social to 991,096 by two hours, and remained allocated on switching back to family history. The diagnostic process working set increased about 2 MiB between the ten-minute and two-hour restores in each mode. Total resident and private memory also reflect allocator reuse, scene resources and caches. These are capacity and process snapshots, with no tracking of transient allocation counts, video RAM or leak behaviour beyond two simulated hours.

**Long family tree.** The preserved executable also ran the [150,000-life synthetic test](Data/9.7/Menu.csv) at normal text size, separate from the real sea. First opening took 32.575 ms. Twenty trials per action gave p95s of 14.778 ms for reopening, 14.404 ms for filtering, 15.996 ms for changing page and 17.721 ms for the population view. These cover CPU work through first Slate paint, excluding GPU presentation.

## Isolation and checks

One game, build or simulation job ran at a time. The [runner](../Tests/Performance97/Session.ps1) checked named competing game, editor, compiler, renderer and study processes before each measured launch, then once per second. It retries both sides of an overlapping pair, up to three attempts. There were **zero detected overlaps in 1,866 polls** across the main matrix (918), audio (120), [engine probes](Data/9.7/Jobs.csv) (438), [drawing](Data/9.7/Draw.csv) (62), buffer experiment (142 + 161) and [native timings](Data/9.7/NativeJobs.csv) (25). The synthetic menu proof used only before and after checks. Brief jobs between polls, other applications, thermal limits and power changes can escape detection. Slow frames alone never cause an exclusion.

The initial unbatched native trial ran with restricted process visibility. We replaced it with the host-monitored run, averaging repeated short windows to reduce noise. The first diagnostic dry run used the wrong assertion for the light switch. We corrected the test to check the displayed comparison and rejected incomplete output. Dry runs are outside all timing tables.

The original executable retained its SHA-256 after testing. Both 32-view wild openings passed, including skip, pause and continuation. The game passed 23 explorer, 27 social, nine sibling, eight place-history, 23 wild, ten lesson, 32 unattended and 22 Civilisation captures. The social proof checked two saves, extinction, reseeding and both directions of observation. Native tests checked mixed histories, classic replay, controller behaviour, sibling and place records and the archived light paths. We kept the existing simulation, renderer, input and sound code, assets, schema and release metadata. Audio coverage here includes mixer timing and selector tests. We did not repeat a full waveform or listening review.

## Reproduce or audit

Use an idle Windows host with host-wide process visibility, PowerShell 7, Node.js, MSVC and Unreal 5.8 as described in [Build](Build.md). The test machine had a Ryzen 7 7735HS with 8 physical cores, 31.19 GiB usable RAM and an RTX 4070 Laptop GPU with 8 GB, driver 552.44. The Acer power plan was active. Clocks were free to vary. We used MSVC 14.44.35207, SDK 10.0.26100.0 and strict floating point for the C core. The primary comparisons deliberately reuse two seas. They do not estimate variation across independent seeds, other hardware, interactive display modes or longer sessions.

To audit the published tables without Unreal, run `node Tests/Performance97/Check.cjs`. The checker recomputes frame means, fps, tail ranks, paired differences, trial order and exclusions, checks quality and hashes against 9.0, and verifies dynamic endpoints against separate native runs. Each column of an interval file is named for the round, cell, attempt and launch order in the matching summary. The 720 rows are in capture order, rounded to 0.0001 ms. The game uses zero-based ranks 360, 684 and 712. The 33 ms count uses the recorded intervals. The original 33.333 ms count comes from unrounded engine times.

To measure again, use the verified Windows folder as `$Windows` and run from a fresh checkout at the reviewed source with these tests. Keep the SDK environment local to that shell. Use new tags and corresponding paths for further runs. Each process gets a fresh user directory in this checkout. The test-only build compiles a Win64 Shipping executable from a copy of Source and Config under Saved, and runs it with a local copy of the same cooked content. No release build or new cook is required.

```powershell
./Scripts/BuildCore.ps1 -Test
./Tests/Performance97/Frames.ps1 -Windows $Windows -Tag Matrix -Rounds 4
./Tests/Performance97/Native.ps1 -Tag Host
./Tests/Performance97/BuildProbe.ps1 -Windows $Windows
./Tests/Performance97/Probe.ps1 -NativeTag Host -Rounds 2
./Tests/Performance97/Frames.ps1 -Windows $Windows -Study Mixer -Tag Audio -Rounds 2
./Tests/Performance97/BuildProbe.ps1 -Windows $Windows -Draw
$draw = "$PWD/Saved/Probe97/Draw/Windows"
./Tests/Performance97/Frames.ps1 -Windows $draw -Tag Draw -Study Draw -Rounds 2
./Tests/Performance97/BuildProbe.ps1 -Windows $Windows -Reuse
$reuse = "$PWD/Saved/Probe97/Reuse/Windows"
./Tests/Performance97/Frames.ps1 -Windows $reuse -Tag Reuse -Study Reuse -Rounds 2
./Tests/Performance97/Frames.ps1 -Windows $reuse -Tag Repeat -Study Reuse -Rounds 2
./Scripts/Verify6.ps1 -Windows $Windows -Explorer -Measure -Tag Family97
```

Review `Saved/Performance97/{Matrix,Host,Probe,Audio,Draw,Reuse,Repeat}` with `node Tests/Performance97/Check.cjs <directory> <study>`, using `Modes`, `Native`, `Probe`, `Mixer`, `Draw`, `Reuse` and `Reuse` respectively. The family test writes `Saved/Checks/Family97/Explorer/Saved/Explorer/Menu.csv`. The frame and probe runners also support `-ReportOnly` with the same tag, study and round count. The independent native checks must still be available.

To repeat the regression checks, run the following in sequence.

```powershell
./Scripts/VerifySocial.ps1 -Windows $Windows -Tag Social97
./Scripts/VerifySiblings.ps1 -Windows $Windows -Tag Siblings97
./Tests/Continuity9/VerifyHistory.ps1 -Windows $Windows
./Scripts/VerifyDawn.ps1 -Windows $Windows -Tag Dawn97
./Scripts/VerifyDawn.ps1 -Windows $Windows -Tag SocialDawn97 -Social
./Scripts/Verify6.ps1 -Windows $Windows -Wild -Tag Replay97
./Tests/Social/Recognition.ps1 -Smoke -Check
./Tests/Social/Run.ps1 -Smoke -Workers 1 -Tag Performance97
./Tests/FamiliarFaces.ps1
./Tests/Cognition/Run.ps1 -Phase Siblings
./Tests/Continuity9/Run.ps1 -Phase Timeline
./Tests/Transmission/Run.ps1 -Smoke -Check
```
