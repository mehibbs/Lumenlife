# The Long Return · Windows review

**12.9 improves crowded scenes and retains the 16 Hz simulation.** On this laptop at 1920 × 1080, 14 of 16 normal-speed cases averaged at least 60 FPS. Eight kept the 95th percentile at or below 16.67 ms. Expect uneven motion on a busy shore, particularly in Two Lights and Body study. If a nearby animal loses detail, pause or press **P** to lock the full profile.

## A return you can try

Start in Wild, hide the HUD with **H**, then restore it and inspect a swimmer with **Enter → Just now**. Press **0** to keep a dated page. Try watching one frond with **5** or a place with **6**. After a jump, return to your page. A photograph still shows the original view, even when the five-minute rewind no longer covers it.

The test sea 71003 illustrates the importance of dates. At 12584 Finn holds frond #118. One tick later it joins #115. Ivy visits its shade at 13894. A later revision belongs to another placement. Inspect the recorded roles before crediting an animal. For an uneventful ending, keep a place when nobody is there. An empty view is evidence about that instant. It says nothing about the whole interval since your last visit.

## Frame times

Each row gives the median of four runs of the final Windows build. The two numbers in each cell refer to the reference seas **91932 / 91638**. The labels quiet and busy identify workloads. They do not guarantee the same population across rules. The slow share counts all 2,880 measured intervals per case.

| Rule | Average FPS | 95th percentile, ms | 99th percentile, ms | Frames over 16.67 ms |
| --- | ---: | ---: | ---: | ---: |
| Wild | 81.59 / 62.52 | 14.03 / 25.16 | 14.84 / 28.21 | 0.38% / 33.58% |
| Second Nature | 80.76 / 65.19 | 14.49 / 22.64 | 15.22 / 26.05 | 0.07% / 27.57% |
| Working Shore | 86.47 / 64.58 | 13.32 / 22.14 | 14.20 / 25.17 | 0.17% / 27.67% |
| Body study | 88.31 / 57.31 | 13.51 / 25.57 | 15.47 / 29.27 | 0.63% / 48.72% |
| Endless Forms | 72.66 / 74.04 | 18.89 / 18.13 | 21.24 / 22.45 | 14.51% / 7.53% |
| Two Lights | 67.64 / 57.67 | 22.52 / 24.40 | 26.44 / 27.59 | 26.56% / 47.47% |
| Shore | 84.66 / 85.00 | 15.46 / 14.04 | 17.96 / 16.16 | 3.16% / 0.80% |
| Reference | 88.62 / 81.91 | 12.70 / 14.10 | 16.54 / 15.93 | 1.04% / 0.80% |

The [11.2 comparison](Data/12.9/Frames112.csv) covers eight rules, two seeds and four speeds with automatic resolution at 100%, 100%, 87% and 75%. The [12.8 comparison](Data/12.9/Frames128.csv) repeats all the 1× cases. The builds share the same native core. The 11.2 matrix is the broad historical comparison. There is no second full-speed matrix against 12.8.

We started at tick 9600, warmed up for 90 draws and timed 720 intervals. The simulation advanced by controlled steps for the frame comparison. Each speed reached its native endpoint. Both builds received the same orbit time input. The benchmark does not report the camera transform. In 12 of 64 cases the opening subject could be lost, so the shots can differ. See `subjectRisk` in the table. None of those cases were at 1×.

There were 516 launches against 11.2. A competing process invalidated one pair in Shore at 10×, sea 91932. Both arms were replaced, with a separate reverse-order check. All 128 launches against 12.8 were clean. The largest increase in the median paired 95th percentile was 8.78% against 11.2. No final comparison exceeded the 10% review limit. The [11.2 pairs](Data/12.9/Pairs112.csv) and [12.8 pairs](Data/12.9/Pairs128.csv) keep launch order and percentage changes. Positive means slower.

## Why the renderer changed

In the [first comparison](Data/12.9/FirstPass.csv), three cases needed a repeat. Body study at 10× in 91638 remained above the limit at +11.02% and +10.05%. The [first change](Data/12.9/FirstRepair.csv) reduced decorative pollen and used screen-space reflections at automatic 10×. Its roughly 3% improvement missed the 5% requirement.

We then reduced mesh detail for secondary animals. The selected animal and visible transfer partner retain their most detailed meshes. The [combined change](Data/12.9/FastRepair.csv) cut mean frame time by 18.16% and 17.65%, and the 95th percentile by 15.77% and 15.44% against the original 12.9 candidate. The final 10× case finished 9.31% faster at the 95th percentile than 11.2.

We tested a [separate 1× crowd budget](Data/12.9/CrowdRepair.csv) in Wild, Body study and Two Lights at 91638. Each of the two four-pair sets improved mean and 95th-percentile time by at least 14%. In the 709 coast comparison, one peripheral animal lost fine eye detail and two rear animals had simpler fins and feet. The selected Lume kept its markings, pose and silhouette. The 1× change excludes full-detail lock, pauses, photos, openings and gallery captures.

## Elapsed play and jumping ahead

A separate [instrumented live build](Data/12.9/Live.csv) ran ten independent 30-second 10× windows across seven rules and a sustained Two Lights run. All eleven delivered 159.97–160.00 ticks per wall second. The longer window reached 49,149 ticks in 307.18 seconds, including 12 recovered stalls. It ran until all measured clocks had reached five minutes. Both [automatic saves](Data/12.9/Autosaves.csv) matched their native ticks. The eleven runs reproduced 745,186 decisions in order.

**Three shorter samples missed wall time.** In busy Two Lights at ¼×, 1× and 3×, a single wall interval of about 0.9 seconds in each run was limited to 0.25 seconds of game time. The runs ended 3, 11 and 30 ticks behind rounded wall expectations. Short-stall recovery applies at 10×. No ordered decision, event or step diverged from the native replay at the ticks actually reached. The cause of the long wall intervals remains unknown.

In [pass A](Data/12.9/FastA.csv) and [pass B](Data/12.9/FastB.csv), the unmodified Shipping overview advanced ordinary Wild by exactly 57,600 ticks per run. At 100× that took 36.003–36.008 seconds. At 300× it took 12.003–12.008 seconds. Stop acknowledgement took at most 0.675 ms and return took at most 18.309 ms. These are scripted measurements inside the game. The [headless paced runs](Data/12.9/Paced.csv) cover Wild and Two Lights. Separate synthetic-clock tests covered both speeds on both seas across all six live rules with automatic saves. They checked history and continuation without measuring rendered throughput. The achieved speed in the overview is the useful number on another machine.

## History, interaction and remaining limits

The history checks restored seven rule histories through tick 115200 and continued to 116080. A separate interrupted Two Lights run reached tick 115200 after restoring its tick 48000 automatic save. The [Explorer test](Data/12.9/Explorer.csv) used 150,000 synthetic lives. Initial opening took 26.42 ms to first CPU paint. Across 20 repetitions per action, the 95th percentile was 11.68 ms for opening, 10.52 for filtering, 11.23 for paging and 12.78 for Population. The click test saw zero layout movement across 165 bounds.

The [native test](Data/12.9/NativeFirst.csv) and [repeat](Data/12.9/NativeRepeat.csv) used 11.2 and 12.8 exports. Raw steps, history, copies, reconstruction and seeks stayed inside the 20% median limit. The maximum individual tick in Body study at 91932 exceeded it twice, +30.87% and +20.25%. Its 95th percentile changed by +0.7% and +1.6%. Other extreme values varied between runs. The native sources and compiled core code sections matched. The slowest samples remain unexplained. The release changes leave that code intact.

Tests used a powered Windows host, build 26300, Ryzen 7 7735HS and RTX 4070 Laptop GPU with driver 31.0.15.5244. Timing runs used isolated profiles with sound and VSync off. The tests do not measure display latency or establish physical keyboard, mouse or speaker comfort. Offscreen proofs checked the two audio profiles, nine paired 4K camera records, replay, save isolation, accessibility layouts and local export. Actual newcomer recognition, a second machine, session-long GPU memory and individual timings for every guide, photo and cancellation path are unverified.

## Reproducing the evidence

The packaged source commit is `d3adce706a2422ede54a078ce33731ad396197d8`. The inner Windows Shipping SHA-256 is `7D451304E1DF6E50253C89DB98DB8B70D98D51B7F190D0596C4912CDA92C5977`. The release tag adds tests and documentation to this runtime. The elapsed diagnostic has a different executable.

Run `node Tests/ReturnFrames/CheckReview.cjs` for an offline cross-check. An optional fresh file path as the last argument recreates the Windows reader input from [the native endpoints](Data/12.9/TasteEndpoints.csv) with the original line endings. For new measurements follow [the build guide](Build.md#the-long-return-verification), [native comparison](../Tests/ReturnNative/README.md), [frame controls](../Tests/ReturnFrames/README.md) and [live diagnostic](../Tests/ReturnLive/README.md). Full runs need the original verified archives and an otherwise idle host.
