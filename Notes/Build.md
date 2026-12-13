# Build, test and capture Lumenlife 8.0

[Return to Lumenlife](../README.md) · [Observer guide](Guide.md) · [Intelligence experiments](Intelligence6.md)

## Build on Windows

Use an installed Unreal 5.8 engine with C++ support and Visual Studio 2022 C++ tools. The tested setup used MSVC 14.44 and Windows SDK 10.0.26100. Install the .NET Framework SDK component if UnrealBuildTool requests NetFxSDK. From a short project path run these commands in PowerShell.

```powershell
./Scripts/BuildCore.ps1 -Test
./Scripts/Wild.ps1 -Count 64
./Scripts/Hunt.ps1 -CheckOnly
./Scripts/Build.ps1 -Phase Compile
./Scripts/Build.ps1 -Phase Run -Width 1920 -Height 1080
./Scripts/Build.ps1 -Phase Proof -Tag wild -Extra @('-LumeWild') -Width 1440 -Height 810
./Scripts/Build.ps1 -Phase Proof -Tag lesson -Extra @('-LumeLesson') -Width 1440 -Height 810
./Scripts/Build.ps1 -Phase Gallery -Tag gallery8 -Width 3840 -Height 2160
./Scripts/Build.ps1 -Phase Package -Tag release8 -Archive "$PWD/Saved/LivingLight8"
./Scripts/Verify6.ps1 -Light -Windows "$PWD/Saved/LivingLight8/Windows" -Tag Release8Proof
./Scripts/Verify6.ps1 -Wild -Bench -Windows "$PWD/Saved/LivingLight8/Windows" -Tag Release8Bench
```

The default installation path is C:\Program Files\Epic Games\UE_5.8. Use the Engine parameter of Build.ps1 to point at a different installation. The example above writes to Saved/LivingLight8/Windows. Without -Archive the default is Saved/Package/Windows. The editor module depends on the static library built by BuildCore.ps1. Compile rebuilds the library automatically. The generated material and audio assets are included. To generate them in a new project copy, move its generated Content/Lumen assets out of Content before running the Assets phase after Compile. Keep any hand edits backed up. The material script intentionally preserves existing assets.

## Living Light

The v8 materials are included in the project. To regenerate just the graphics in a working copy, move the affected `Content/Lumen/M_*8.uasset` files to a backup directory outside Content, then run `./Scripts/Build.ps1 -Phase Light -Tag optics`. A repeat run preserves existing graphs. Look for `LUMEN_LIGHT_OK` and check how many assets were built. The commandlet's Python runs only in the editor.

- **Anatomy.** `LivingTissue.py` interprets a second UV channel on the shared skin and glass meshes. The first coordinate distinguishes mantle, plate, sole, fin, bell and contact patches. The second contains local thickness, surface relief or moisture. Both mesh creation and vertex updates supply these values.
- **Habitat.** `LivingSea.py` gives the bell and water column a shared clock. Wetness varies with elevation and rain. The water mesh sends signed depth and wake strength through UV0. The normal launch uses the opaque water material to preserve the sun path in the storm. Add `-LumeLagoon` to compare the Single Layer Water experiment. It reveals the lit bed and reflects the outer coast, but can darken water at low angles.
- **Framing.** The wildlife camera scores lines of sight at contact and holds its choice for the replay. A return pursuit tries to keep each animal on the same side. The labels for two simultaneous transfers remain independent. The photography shortcut leaves the same replay in control.

### Reproduce the views

The `Gallery` phase takes nine native-resolution stills and writes `Gallery.csv`. The packaged executable accepts `-LumeCapture -RenderOffscreen -NoSound -windowed -ForceRes -ResX=3840 -ResY=2160`. Use a separate `-UserDir` for each proof. A new subdirectory under `Saved/Gallery` contains the images and record. Verify that directory with `./Scripts/CheckGallery.ps1 -Gallery <folder>`. Supply `-Reference <second-folder>` to compare viewed times, identities, camera position, lens angles and both hashes. Specify the width and height if using a different resolution.

`Verify6.ps1 -Light` runs the crossing twice with storm and calm weather, the orbital opening, all wild views, the classic lesson, the unattended observer including a clean photo and the shelter film. All run offscreen with sound disabled. The checks use the normal simulation and the package's own save and replay paths.

### Compare performance

Run this separately from compiling, capturing and other demanding work. Both directories should contain the corresponding Windows build. The previous release is the local timing reference.

```powershell
./Scripts/BenchLight.ps1 -Baseline "$PWD/Saved/LongWatch71/Windows" -Windows "$PWD/Saved/LivingLight8/Windows" -Tag Compare8
./Scripts/Verify6.ps1 -Wild -Bench -Showcase -Width 2560 -Height 1440 -Windows "$PWD/Saved/LivingLight8/Windows" -Tag Showcase8
```

The first command alternates which build goes first across three pairs per speed. `Saved/Checks/Compare8.csv` contains the summaries. Each game run writes its own 720 intervals. The script compares simulation state, tick, population range, resolution and detail, and checks the ecology hash across all runs that report it. The 7.1 timing report lacks this last field. Use `-ReportOnly` to recheck existing results. The simulation advances in fixed steps. The live orbit and its damping respond to elapsed time, so the views can differ slightly between runs. Use the gallery for repeatable camera positions.

## Checks

- **The Long Watch** uses PowerShell 7, Node.js and the same MSVC and SDK tools as the core. The [full study](LongWatch.md#repeat-the-experiment) generates the data for the in-game pages under `Saved/Hunt`. The game builds directly from the archived `Source/Lumenlife/HuntResults.h`. The native test replays wild seed 306 with probes and checks both hashes.

- **Wild shores** use `ll_init_wild`. Run `./Scripts/Wild.ps1 -CheckOnly` for the short mechanism and replay checks. The full command above produces `Saved/Wild/Wild-70001-64-12.csv`. Compare its lines to [the 64 archived results](Data/7.0/Wild.csv). See [simulation rules](Tide.md).
- **Wild proof** captures 23 views. It checks the atlas, stepping, highlights, the rewind limit, four autosaves, restoration and a same-seed restart in Sea 709. It then reconstructs Sea 71044, checks both same-tick return drains, cycles all three study pages, plays Tara and Eos in order and returns to Sea 709. Success writes `Wild/Verified.txt` with both hashes. The proof uses a separate `ProofWorlds8` directory. Keep the default proof seed because arbitrary worlds may lack specific encounters. The `-Wild` switch to Verify6 adds this proof to the earlier Shipping checks. For benchmarks the live scene uses wild seed 709. Add `-LumeClassic` to `-LumeBench -LumeLive` to measure the older scene.
- **Play shortcuts** are copied next to the packaged executable by the Package phase. Ordinary launch picks a random seed. `-LumeSeed=709` starts the same wild sea at the beginning. `-LumeAtlas` starts at ten minutes with the atlas open. `-LumeHunt` opens Tara's pursuit log at tick 40,789. No network connection is needed.

- **What Zora kept** runs the native fork regression as part of BuildCore -Test. `./Scripts/Intelligence.ps1 -Test Replay` runs it independently. See Intelligence6.md for all comparisons. Verify6 checks the shipping build in isolated user folders. Use `./Scripts/Verify6.ps1 -Bench -Baseline 'C:\path\to\Lumenlife-5'` to run the paired benchmarks.

- **Classic opening** starts with T during play or with `-LumeBegin` on launch. Ordinary launch starts a fresh wild sea. The benchmark and capture switches default to Landfall for comparison with prior builds. Add `-LumeBegin` to test the first act. For instance, `./Scripts/Build.ps1 -Phase Proof -Tag first -Extra @('-LumeBegin')` captures 26 observations from orbit through the first crossing. `-Phase Tour -Extra @('-LumeBegin')` writes 780 game frames to Saved/Overture, including two seconds after the title. Encode them with Scripts/EncodeOpening.ps1 and a local FFmpeg executable. The packaged build accepts the same `-LumeBegin` flag alongside `-LumeProof`, `-LumeBench` or `-LumeTour`.

- **Core** runs the C engine at 16 Hz with a strict floating point environment, independently of the host rendering thread. Origins checks the first two meals, birth, mutual exchange, handoff and landing directly against simulation events. The Coast test checks seed 306 at the original landing, across the first step and after 10 minutes. It verifies deterministic continuation after copying a complete simulation.
- **Civilisation** uses `./Scripts/Build.ps1 -Phase Proof -Tag site -Extra @('-LumeCiv')`. A save and load, a pinned replay beyond five minutes, named carrier and guest, the keyboard shortcuts, field notes and title all have checks. Use `-Phase Tour -Extra @('-LumeCiv')` to write 720 game frames under Saved/CivReel. Scripts/EncodeWeave.ps1 takes a local FFmpeg executable. The shipping executable accepts the same -LumeCiv flag alongside -LumeBench, -LumeTour or -LumeProof. With no diagnostic flags, -LumeCiv starts the film directly.
- **Continuity** uses `./Scripts/Continuity.ps1 -Archive41 C:\path\to\Lumenlife-4.1-Source.zip`. It needs the trusted 4.1 source archive. It compiles the common state probe against both versions under Saved/Continuity and compares seed 306. The shared fields stay identical through tick 4,139.
- **Learning study** runs with `./Scripts/Study.ps1`. Add `-CheckOnly` for a quick verification or `-ReportOnly` to summarise the supplied observations. The earlier 4.1 archive retains the native versus WebAssembly compatibility checks for that version.
- **Watch** exercises twelve simulated minutes of hands-off viewing before issuing any observer action. Run `./Scripts/Build.ps1 -Phase Proof -Tag watch -Extra @('-LumeWatch')` or supply `-LumeWatch` to the offscreen Windows build with an isolated `-UserDir`. This diagnostic writes a test save. It checks journal, family, weather, replay, saving, loading, hit targets and return to live. The 31 observer views include quiet play, family history and the named coast. A separate F8 capture checks a clean photograph and restoration of the controls.
- **Proof** runs the offscreen editor game and produces eight standard views, a startup title, four storm views, two live walking views and a verified round trip through save and resume. Run `./Scripts/Build.ps1 -Phase Proof -Tag pass1`. Use `node Tests/Frames.cjs pass1` with pngjs installed for simple exposure checks and optional comparison with a second tag. Simulation hashes should stay identical across visual changes.
- **Bench** uses a 90-frame warmup and 720 timed frames. Add `-Extra @('-LumeLive')` for a busy 10× run with a moving camera and live brain panel. Results measure the time between game ticks including waiting for rendering. They do not isolate GPU execution. For the packaged game use `-LumeBench -RenderOffscreen -NoVSync -NoSound -windowed -ForceRes -ResX=1920 -ResY=1080` with a distinct `-UserDir` for each test. The full profile uses 100% resolution with TSR. Automatic 3× and 10× play request 87% and 75% respectively. Use `-LumeNative` to force the full profile, `-LumeFullGeometry` to include remote off-camera geometry or `-LumeCalm` to disable weather. Combine `-LumeLive` with `-LumePace1` or `-LumePace3` for slower comparison runs.
- **Tour** records 648 in-engine frames. Scripts/EncodeTour.ps1 combines them with the supplied Lumenlife masters using a local FFmpeg executable. The editor writes Saved/Reel. The packaged game accepts `-LumeTour` with the same offscreen switches. Use EncodeTour's Reel parameter to specify its capture directory.
- **Gatherings** is an offline observer for local births, teaching and contact. `./Scripts/BuildCore.ps1 -Survey` compiles the instrumented program, produces two CSV files in Saved/Survey and runs the event queries using Node.js. It only reads simulation events.

## 8.0 verification

The Windows Shipping build completed 143 captures at 1920 × 1080. There were 15 views each of storm and calm, 26 of the opening, 23 wild, 10 lesson, 31 unattended observer, one F8 photo and 22 Civilisation. The controls returned after the photo. Storm and calm wrote the same state at tick 3,500. The unattended observer checked save and resume. The release uses `Worlds8` and the tests kept separate save directories.

Sea 709 at tick 9,600 retained the 7.1 world hash `3312381551` and ecology hash `3506400662`. All 64 wild survey rows and 343 shelter study rows matched. The core, encounter, lesson and pursuit regressions passed. The eight standard editor snapshots passed exposure checks and retained their simulation hashes.

The 23 wild views also completed at 2560 × 1440 with `-LumeShowcase -LumeLagoon` and the same two hashes. Earlier layout checks covered 1280 × 720 and 3440 × 1440. The normal launch keeps the brighter reflection on the storm crossing. For a clearer view of the bed in the shallows, try the optional water material.

The [nine camera records](Data/8.0/Gallery.csv) come from the native 3840 × 2160 run. The 1920 × 1080 run agreed on the seeds, ticks, replay cursors, subjects, camera transforms, fields of view and both checksums. The classic views have no wild ecology and record zero for that field. To check a new capture, run `./Scripts/CheckGallery.ps1 -Gallery <folder> -Reference Notes/Data/8.0` from the project root.

### Performance

These are whole-frame timings on one Windows 11 machine with a Ryzen 7 7735HS and an RTX 4070 Laptop GPU (8 GB, driver 552.44). The Acer power plan was active. Clocks were free to vary. Each pass ran offscreen without sound or vertical sync. The first 90 frames warmed up the scene. The next 720 timed frames include waits for rendering. These results exclude startup.

The [18 timed runs](Data/8.0/Timing.csv) compare 7.1 (`baseline`) with 8.0 (`candidate`) at 1920 × 1080 in Sea 709. The earlier build ran first in pairs 1 and 3, second in pair 2. Each value is the median of three run summaries, except for the range and the total count of slow frames. Resolution percentages apply before temporal upsampling.

| Speed | Scale | Build | Mean fps | Range of means | p50 ms | p95 ms | p99 ms | Over 33.333 ms / 2,160 |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1× | 100% | 7.1 | 59.83 | 59.82–60.02 | 16.06 | 23.64 | 30.22 | 2 |
| 1× | 100% | 8.0 | 60.53 | 59.74–60.67 | 16.13 | 23.84 | 29.47 | 5 |
| 3× | 87% | 7.1 | 68.56 | 64.65–69.14 | 14.00 | 21.60 | 24.57 | 0 |
| 3× | 87% | 8.0 | 69.75 | 69.14–70.58 | 13.79 | 21.02 | 22.67 | 0 |
| 10× | 75% | 7.1 | 83.90 | 83.65–84.63 | 11.07 | 18.32 | 21.26 | 0 |
| 10× | 75% | 8.0 | 84.91 | 83.23–85.23 | 10.79 | 18.58 | 20.56 | 0 |

The two builds had the same final tick, population range, world checksum and quality tier at each speed. The 8.0 ecology checksum also repeated in every run at each speed. The small differences in mean frame rate are within the range of machine variation. Normal speed has the least headroom. In the second 8.0 pass it averaged 59.74 fps, with a 24.46 ms p95 and a 32.10 ms p99. The slow frames cluster near the end of the orbit in both builds.

One [Showcase run](Data/8.0/ExtraTiming.csv) at 2560 × 1440, 100% scale and 1× averaged **54.07 fps** with 24.42 ms p95. The native 4K gallery measures still quality only.

Three other seas were slower in 8.0. These are individual 10× samples, with the 8.0 runs collected together before the 7.1 runs. For each seed the population range and final world checksum matched. None of these six runs exceeded 33.333 ms on a measured frame. Peak working set is Windows process memory sampled during the 8.0 passes. It excludes dedicated GPU memory.

| Sea | Living | 7.1 fps | 8.0 fps | 8.0 p95 ms | Peak working set |
| --- | ---: | ---: | ---: | ---: | ---: |
| 70037 | 42–66 | 56.01 | 53.88 | 22.37 | 1,547 MiB |
| 70052 | 23–42 | 77.24 | 70.98 | 18.94 | 1,677 MiB |
| 70057 | 7–8 | 92.94 | 87.57 | 15.48 | 1,580 MiB |

To repeat an individual sample, append `-LumeLive -LumePace10 -LumeSeed=70037` to the packaged benchmark command under **Checks**. Change the seed for the other two seas. The complete [additional timings](Data/8.0/ExtraTiming.csv) include both builds.

## 7.1 verification

The release build passed the 23 wild, 10 lesson, 31 watch and 22 Civilisation captures at 1920 × 1080 with isolated saves and sound off. Sea 709 at tick 9,600 returned world hash `3312381551` and ecology hash `3506400662`. The earlier 64 wild survey rows and 343 shelter-study rows matched their archives.

These local Shipping measurements come from a standalone pass after other build and capture work finished. Each speed used 720 timed frames. Frame times include rendering waits. Concurrent runs on the same machine were slower.

| Live speed | Mean fps | 95th percentile frame time | Final state hash |
| --- | ---: | ---: | ---: |
| 1× | 68.46 | 21.35 ms | 3914248159 |
| 3× | 77.83 | 19.55 ms | 4007204271 |
| 10× | 93.66 | 16.82 ms | 177130387 |

## Layout

The C core and neural controller are under Bridge/Core. The classic World byte layout is unchanged. Rebuild native clients against Source/ThirdParty/Lumen/LumenCore.h. LLActor and LLPicture grew in 7.0, and ll_size() now includes the separate ecology and encounter history. LumeInquiry.h and Bridge/Inquiry.inc expose a separate versioned observation interface. LessonMemory.cpp checks the two paths and manages bookmarks. LessonControls.cpp and LessonSheet.inl drive the replay. SiteMemory keeps the first shared shelter independently of the five-minute timeline. Resume reconstructs a checked .lumen snapshot under the matching rules for up to seven simulated days. Longer histories are archival only.

FirstTide handles the planet, descent, discovery captions and the lens handoff. The orbit and the bioluminescent water column use M_Orbit and M_Current8. M_Stratus8 forms the cloud banks. The older M_Deep material remains available for comparison. TideType.h draws the engraved wordmark from the 3.0 contours. LumeClock drives simulation and replay. Bridge/History.inc mirrors the observation data at each tick alongside every checkpoint. LivingJournal.cpp chooses brief notices from that record. Landfall handles the camera, controls and capture. LumeShoal batches animated meshes. LumeHabitat builds the landscape, sea, lighting and sky. LumeHUD renders the observer controls. All geometry uses the simulation’s coordinate space. The shoreline material reads signed water depth from the displaced mesh. Clocks, camera motion, plant geometry and particle lighting never consume the simulation random stream.

See Bridge/Audio/README.md, Weave.md and FirstTide.md for the public-domain editions, existing performances, cue timing and effects. Unreal Engine and its build tools are separate from this project archive.
