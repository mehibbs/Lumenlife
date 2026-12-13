# Build, test and capture Lumenlife 7.1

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
./Scripts/Build.ps1 -Phase Package -Tag release71 -Archive "$PWD/Saved/LongWatch71"
./Scripts/Verify6.ps1 -Wild -Windows "$PWD/Saved/LongWatch71/Windows" -Tag Release71Proof
./Scripts/Verify6.ps1 -Wild -Bench -Windows "$PWD/Saved/LongWatch71/Windows" -Tag Release71Bench
```

The default installation path is C:\Program Files\Epic Games\UE_5.8. Use the Engine parameter of Build.ps1 to point at a different installation. The example above writes to Saved/LongWatch71/Windows. Without -Archive the default is Saved/Package/Windows. The editor module depends on the static library built by BuildCore.ps1. Compile rebuilds the library automatically. The generated material and audio assets are included. To generate them in a new project copy, move its generated Content/Lumen assets out of Content before running the Assets phase after Compile. Keep any hand edits backed up. The material script intentionally preserves existing assets.

## Checks

- **The Long Watch** uses PowerShell 7, Node.js and the same MSVC and SDK tools as the core. The [full study](LongWatch.md#repeat-the-experiment) generates the data for the in-game pages under `Saved/Hunt`. The game builds directly from the archived `Source/Lumenlife/HuntResults.h`. The native test replays wild seed 306 with probes and checks both hashes.

- **Wild shores** use `ll_init_wild`. Run `./Scripts/Wild.ps1 -CheckOnly` for the short mechanism and replay checks. The full command above produces `Saved/Wild/Wild-70001-64-12.csv`. Compare its lines to [the 64 archived results](Data/7.0/Wild.csv). See [simulation rules](Tide.md).
- **Wild proof** captures 23 views. It checks the atlas, stepping, highlights, the rewind limit, four autosaves, restoration and a same-seed restart in Sea 709. It then reconstructs Sea 71044, checks both same-tick return drains, cycles all three study pages, plays Tara and Eos in order and returns to Sea 709. Success writes `Wild/Verified.txt` with both hashes. The proof uses a separate `ProofWorlds71` directory. Keep the default proof seed because arbitrary worlds may lack specific encounters. The `-Wild` switch to Verify6 adds this proof to the earlier Shipping checks. For benchmarks the live scene uses wild seed 709. Add `-LumeClassic` to `-LumeBench -LumeLive` to measure the older scene.
- **Play shortcuts** are copied next to the packaged executable by the Package phase. Ordinary launch picks a random seed. `-LumeSeed=709` starts the same wild sea at the beginning. `-LumeAtlas` starts at ten minutes with the atlas open. `-LumeHunt` opens Tara's pursuit log at tick 40,789. No network connection is needed.

- **What Zora kept** runs the native fork regression as part of BuildCore -Test. `./Scripts/Intelligence.ps1 -Test Replay` runs it independently. See Intelligence6.md for all comparisons. Verify6 checks the shipping build in isolated user folders. Use `./Scripts/Verify6.ps1 -Bench -Baseline 'C:\path\to\Lumenlife-5'` to run the paired benchmarks.

- **Classic opening** starts with T during play or with `-LumeBegin` on launch. Ordinary launch starts a fresh wild sea. The benchmark and capture switches default to Landfall for comparison with prior builds. Add `-LumeBegin` to test the first act. For instance, `./Scripts/Build.ps1 -Phase Proof -Tag first -Extra @('-LumeBegin')` captures 26 observations from orbit through the first crossing. `-Phase Tour -Extra @('-LumeBegin')` writes 780 game frames to Saved/Overture, including two seconds after the title. Encode them with Scripts/EncodeOpening.ps1 and a local FFmpeg executable. The packaged build accepts the same `-LumeBegin` flag alongside `-LumeProof`, `-LumeBench` or `-LumeTour`.

- **Core** runs the C engine at 16 Hz with a strict floating point environment, independently of the host rendering thread. Origins checks the first two meals, birth, mutual exchange, handoff and landing directly against simulation events. The Coast test checks seed 306 at the original landing, across the first step and after 10 minutes. It verifies deterministic continuation after copying a complete simulation.
- **Civilisation** uses `./Scripts/Build.ps1 -Phase Proof -Tag site -Extra @('-LumeCiv')`. A save and load, a pinned replay beyond five minutes, named carrier and guest, the keyboard shortcuts, field notes and title all have checks. Use `-Phase Tour -Extra @('-LumeCiv')` to write 720 game frames under Saved/CivReel. Scripts/EncodeWeave.ps1 takes a local FFmpeg executable. The shipping executable accepts the same -LumeCiv flag alongside -LumeBench, -LumeTour or -LumeProof. With no diagnostic flags, -LumeCiv starts the film directly.
- **Continuity** uses `./Scripts/Continuity.ps1 -Archive41 C:\path\to\Lumenlife-4.1-Source.zip`. It needs the trusted 4.1 source archive. It compiles the common state probe against both versions under Saved/Continuity and compares seed 306. The shared fields stay identical through tick 4,139.
- **Learning study** runs with `./Scripts/Study.ps1`. Add `-CheckOnly` for a quick verification or `-ReportOnly` to summarise the supplied observations. The earlier 4.1 archive retains the native versus WebAssembly compatibility checks for that version.
- **Watch** exercises twelve simulated minutes of hands-off viewing before issuing any observer action. Run `./Scripts/Build.ps1 -Phase Proof -Tag watch -Extra @('-LumeWatch')` or supply `-LumeWatch` to the offscreen Windows build with an isolated `-UserDir`. This diagnostic writes a test save. It checks journal, family, weather, replay, saving, loading, hit targets and return to live. The 31 captures include quiet play, family history and the named coast.
- **Proof** runs the offscreen editor game and produces eight standard views, a startup title, four storm views, two live walking views and a verified round trip through save and resume. Run `./Scripts/Build.ps1 -Phase Proof -Tag pass1`. Use `node Tests/Frames.cjs pass1` with pngjs installed for simple exposure checks and optional comparison with a second tag. Simulation hashes should stay identical across visual changes.
- **Bench** uses a 90-frame warmup and 720 timed frames. Add `-Extra @('-LumeLive')` for a busy 10× run with a moving camera and live brain panel. Results measure the time between game ticks including waiting for rendering. They do not isolate GPU execution. For the packaged game use `-LumeBench -RenderOffscreen -NoVSync -NoSound -windowed -ForceRes -ResX=1920 -ResY=1080` with a distinct `-UserDir` for each test. The full profile uses 100% resolution with TSR. Automatic 3× and 10× play request 87% and 75% respectively. Use `-LumeNative` to force the full profile, `-LumeFullGeometry` to include remote off-camera geometry or `-LumeCalm` to disable weather. Combine `-LumeLive` with `-LumePace1` or `-LumePace3` for slower comparison runs.
- **Tour** records 648 in-engine frames. Scripts/EncodeTour.ps1 combines them with the supplied Lumenlife masters using a local FFmpeg executable. The editor writes Saved/Reel. The packaged game accepts `-LumeTour` with the same offscreen switches. Use EncodeTour's Reel parameter to specify its capture directory.
- **Gatherings** is an offline observer for local births, teaching and contact. `./Scripts/BuildCore.ps1 -Survey` compiles the instrumented program, produces two CSV files in Saved/Survey and runs the event queries using Node.js. It only reads simulation events.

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

FirstTide handles the planet, descent, discovery captions and the lens handoff. The orbit and the bioluminescent water column use M_Orbit and M_Current. M_Stratus forms the cloud banks. The older M_Deep material remains available for comparison. TideType.h draws the engraved wordmark from the 3.0 contours. LumeClock drives simulation and replay. Bridge/History.inc mirrors the observation data at each tick alongside every checkpoint. LivingJournal.cpp chooses brief notices from that record. Landfall handles the camera, controls and capture. LumeShoal batches animated meshes. LumeHabitat builds the landscape, sea, lighting and sky. LumeHUD renders the observer controls. All geometry uses the simulation’s coordinate space. The shoreline material reads signed water depth from the displaced mesh. Clocks, camera motion, plant geometry and particle lighting never consume the simulation random stream.

See Bridge/Audio/README.md, Weave.md and FirstTide.md for the public-domain editions, existing performances, cue timing and effects. Unreal Engine and its build tools are separate from this project archive.
