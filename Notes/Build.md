# Build, test and capture Lumenlife 14.x Discovery

## Deep Time

Use PowerShell 7 on Windows x64 with Visual Studio 2022 C++ tools, a Windows SDK, Node.js, .NET Framework 4.8 and Unreal Engine 5.8. A desktop-only build can exercise Quick Start without installing Unreal. Run from the repository root.

```powershell
./Tests/EngineNative/Run.ps1 -Growth
./Simulate/Build.ps1
./Tests/Simulate/Run.ps1 -Phase transport
./Tests/Simulate/Run.ps1 -Phase engine
./Tests/Simulate/Run.ps1 -Phase view
./Tests/Simulate/Run.ps1 -Phase mind
```

For the complete game, use a fresh archive path. The release phase builds the editor and native library, cooks Shipping, installs the desktop entry point alongside the standalone engine and checks the original dawn diagnostic. The two attached-view tests use isolated profiles, offscreen rendering and no sound.

```powershell
./Scripts/Build.ps1 -Phase Release -Archive "$PWD/Saved/DeepRelease" -Tag DeepRelease
./Tests/Simulate/Run.ps1 -Windows Saved/DeepRelease/Windows -Phase pair
./Tests/Simulate/Run.ps1 -Windows Saved/DeepRelease/Windows -Phase intro
```

Open **Saved/DeepRelease/Windows/Lumenlife.exe**. The root launcher uses the default staged package. When that package is in use, add `-IsolatedStage` and a fresh `-Tag` to the release command. This stages under `Saved/Checks/<tag>/Stage`, leaves the running game alone and launches from the new archive when you open its Lumenlife.exe. The inner Shipping executable needs a live session for ordinary play. The new [player guide](../Simulate/README.md) describes the routes and saves. The older sections below also cover standalone research and previous releases. Use their original versions for version-specific instructions.

The root **Play Lumenlife.cmd** checks for the Discovery engine library and both views in the default stage. An isolated build leaves that shortcut unchanged. Run a normal Release to update it. The engine and view checks use disposable profiles to test exit without saving and confirmed deletion.

For the Mind viewer, the `mind` phase drives a non-activating offscreen WPF window against an isolated engine. It checks the first decision fixture, individual controls, hand availability, switching subjects, inactive views and extinction. Use `-Phase pace` on a quiet machine for short repeated comparisons at each speed. It alternates the order of never opened, closed and visible Mind views. Timings include UI work and are sensitive to machine load.

For Explore, run `./Tests/WatchView/Run.ps1` for flight geometry and camera transitions. The packaged `pair` check exercises WASD with and without right mouse held, verifies that mouse movement only turns the camera while held, and checks Ctrl+S and Follow on paused frames. A separate live visit starts at 1× without a Space press. Compare the final tick against a continuous run. Inspect `Flight.png` under each visit’s saved directory. Check that Explore opens full screen by default, the first movement explains wheel speed and a centre click still selects a Lume without a dot. In a window, check that moving the mouse past the screen edge keeps turning, releasing right mouse restores the pointer, and Alt+Tab ends mouse look until the next press. Check that the cursor can still reach Help and Save.

### Check Explore graphics

The Windows cook includes the six Discovery materials from `Content/Lumen`. [Discovery.py](../Content/Python/Discovery.py) builds the water, stone, leaves, underwater kelp, eye and outer film. [LumeMaterials.h](../Source/Lumenlife/LumeMaterials.h) selects each revision. Other surfaces still use the earlier graphs. In a scratch checkout, move only the affected `M_*14.uasset` files outside Content and run `./Scripts/Build.ps1 -Phase Light -Tag RebuildArt`. The builder preserves existing assets.

Run `python -B Tests/GraphicsStudy/Check.py <path-to-x64-dxc.exe>` with the Windows SDK compiler. It compares generated expressions with the saved material packages and compiles each expression separately. Use `./Tests/CoastView/Run.ps1` for the terrain, kelp and water geometry and `./Tests/ContactView/Run.ps1 -CheckRib -RecordedEvents` for contact with fronds.

For a visual comparison use the [nine gallery frames](#reproduce-the-views) and check the reference CSV for identical cameras, subjects, ticks and world hashes. Examine the submerged view, a crowded bank, the storm reflection and night. Check an ordinary attached flight as well. The gallery uses extra detail. For a 1× timing run use `-LumeBench -LumeLive -LumePace1 -LumeSeed=91638` with the [packaged benchmark flags](#checks). This diagnostic uses a fixed simulation step and measures frame intervals, including rendering waits. It does not measure the standalone engine’s maximum speed.

## Build storage

Successful Compile, Prepare and Package steps in a linked Git worktree automatically clear the Win64 precompiled headers and object files written during that step. Use one build at a time per checkout. The primary checkout keeps its incremental build cache. Package and Release report free space on the build drive and warn below 50 GiB.

For a disposable proof run, use a fresh tag and add `-TemporaryCaptures` to `./Scripts/Build.ps1 -Phase Proof`. After seven days, the next successful Compile, Prepare, Proof, Package or Release in that checkout removes unchanged PNG copies recorded directly under `Saved/Checks/<tag>`. Add a file named `.keep` there to retain the run. Ordinary captures, logs, nested profiles, saves, failed runs and existing evidence stay in place. Use ordinary proof runs for release evidence.

Run `./Tests/BuildStorage.ps1` for the isolated retention checks. Before retiring a linked checkout, inspect its ignored files as well as Git status. A clean checkout can still contain test evidence or a playable package.

## Lucky Thirteen verification

Run `node Tests/CheckRefactor.cjs` to recheck the [13.8 performance comparisons](Review138.md) from the archived measurements without launching the game.

Keep the original 12.9 commit in local history. The [comparison protocol](Refactor.md) covers the paired native run and the [C checks](CChecks.md) describe the pinned tools. From a full checkout, run the following checks in PowerShell 7.

```powershell
./Scripts/CChecks/Install.ps1
./Tests/CChecks/Run.ps1 -ReadOnly
./Scripts/CChecks.ps1
node Tests/ProbeSites.cjs
./Tests/Contracts/Run.ps1
./Tests/Parity/Run.ps1
./Tests/SaveCompatibility/Run.ps1
```

The site check finds missing or duplicated measurements before compiling studies. The contract test builds the same client as C11 and C++17. Parity compares each tick with the original source, then reconstructs from seed and replays a copied snapshot. Keep all three results. A stable layout alone says nothing about the order of a decision.

## The Long Return verification

See [the measured results and omissions](Review129.md). Run `node Tests/ReturnFrames/CheckReview.cjs` to check the saved tables without launching the game. The final 12.9 comparisons use [RunCrowd.ps1](../Tests/ReturnFrames/RunCrowd.ps1) and the reviewed package identity. Use a fresh run tag on an idle powered Windows system. Supply the original packaged Windows folders and the inner Shipping hash. The example below assumes `$Prior` holds the 11.2 folder and `$Previous` holds 12.8.

```powershell
$reference = Join-Path $PWD 'Saved/Reader112.csv'
node Tests/ReturnFrames/CheckReview.cjs $reference
$runner = './Tests/ReturnFrames/RunCrowd.ps1'
& $runner -Phase Check
$options = @{
    Candidate = $Windows
    CandidateCommit = 'd3adce706a2422ede54a078ce33731ad396197d8'
    CandidateSHA256 = '7D451304E1DF6E50253C89DB98DB8B70D98D51B7F190D0596C4912CDA92C5977'
    Taste = $reference
    Operator = 'bench'
}
& $runner -Phase Prepare -Tag Review112 -Baseline 11.2 -Prior $Prior @options
& $runner -Phase Batch -Tag Review112
& $runner -Phase Prepare -Tag Review128 -Baseline 12.8 -Prior $Previous @options
& $runner -Phase Batch -Tag Review128
```

Use [the live reader](../Tests/ReturnLive/README.md) for the separate elapsed test. Its report retains failed windows. The initial 12.9 measurements used [Run129.ps1](../Tests/ReturnFrames/Run129.ps1). The two 10× experiments used [the renderer comparison](../Tests/ReturnFrames/Repair.md). For the 1× trial use the final runner with `-Baseline 12.9`, the original 12.9 archive as `-Prior` and `-Cells '112-91638-1,3-91638-1,101-91638-1'` at preparation.

Run `./Tests/FastForward/Session.ps1 -AllRules -Tag AllSeas` to compare the full one-hour session, automatic restore and continuation against uninterrupted play at 100× and 300×. It uses a synthetic clock and finishes with a separate two-hour interrupted run. Use the packaged delivery test for actual speeds.

Run `./Tests/ReturnView/Run.ps1 -Windows $Windows -Baseline $Prior -Tag Matched` with the earlier and current Windows directories. This compares the subject, lens, date and world checksums of all nine gallery shots and checks six learning diagrams and three recorded light decisions. Use `./Tests/ReturnView/Compare.ps1 -Run ./Saved/ReturnView/Matched -Out ./Saved/Comparison` to make a local viewer. Keep the two image directories beside `index.html`.

Run `./Scripts/VerifySiblings.ps1 -Windows $Windows -Tag FamilyReturn` on the new package. The scripted visit can leave the camera following the selected Lume. Release the lens before checking that quit confirmation can be cancelled without losing the fractional cursor.

## A Habit of Its Own? verification

Run `./Tests/HabitView/Run.ps1 -Phase View` to check the 28 cards and menu bindings. Use `./Tests/HabitView/Proof.ps1 -Editor -Tag TurnsA -Width 1280 -Height 720 -Large` with the compiled game. For Shipping replace `-Editor` with `-Windows <archive-folder>` and use a fresh tag. Check the exit to Worlds and the independent Field Guide route.

To reproduce the recording, run `./Tests/HabitView/Run.ps1 -Phase Capture` once and pass its directory name to `./Tests/HabitView/Run.ps1 -Phase Review -Tape <name>`. Review uses the stored decisions. It checks the hashes and reconstructs the embedded recording on copies. Retain the four local binary files with their hash table for repeats.

### What the comparison covers

The four historical Wild seeds 71001–71004 matched the eight reference checkpoints at ticks 1920 and 9600. Across 157,330 decisions in 420 lives, 1,741 approaches met the window. Of those lives, 108 qualified for the comparison. Selection used the first eligible life in each sea by ID, requiring four earlier and two later chances spanning both sides. The first sea supplies the displayed recording. The other three supply context.

After 16 decisions without the signal, Nico turned towards it on 16 of 32 test starts both before and after the earlier observations. Birth weights and an omitted signal also preserved the two later turn directions in the recorded scenes. These historical examples cannot establish an acquired response, a survival benefit or a population effect. The recording and tests leave live learning unchanged.

## The Patient Camera verification

Run `./Tests/PatientCamera/Run.ps1`, `./Tests/WatchView/Run.ps1`, `./Tests/FrondFollow/Run.ps1` and the guide film tests. For the live route run `./Scripts/VerifyObservation.ps1 -Editor -Route Director -Tag CameraA`. Replace `-Editor` with `-Windows <archive-folder>` for Shipping. Review the animal, grip, join and manual takeover frames. Check that seed 71003 reaches tick 12585 with the same world and tide as the Frond route. Repeat the offline film check for the separate page retrospective.

## A Life in Moments verification

Run `./Tests/GuideFilm/Run.ps1` and `./Tests/GuideShelf/Run.ps1`. Use `./Tests/GuideFilm/Verify.ps1 -Phase Run -Tag StoryA` with a compiled editor. For Shipping add `-Executable` with the absolute path to the archived inner Win64 executable. Use a fresh tag for each run.

Check the return to tick 309, two real pictures and one dated record. Inspect the three frames and open `Saved/Film/StoryA/Offline/Story.html` in isolation. The portable story contains its pictures and transcript. It requires neither the sea nor a player installation.

## My Field Guide verification

Use `./Tests/FieldGuide/Run.ps1` for storage, save identity, recovery and coverage, and `./Tests/GuideShelf/Run.ps1` for shelf actions and layouts. Compile the game and run `./Tests/GuideShelf/Verify.ps1 -Phase Run -Tag Guide125` with a new tag. Supply `-Windows $Windows` to run on a package. The test checks picture ownership, editing and reopening a linked manual save in a dedicated proof profile.

## Look Closer verification

Run `./Tests/Observation/Run.ps1`, `./Tests/Family124/Run.ps1` and `./Tests/JustNow/Run.ps1`. Verify the packaged path with `./Scripts/VerifyObservation.ps1 -Windows $Windows -Route Observation`. The Explorer proof also writes `Branches.txt`. Include `-LumeBranchPictures` with the Explorer proof to capture the dated outline separately.

## A Bend in the Shore verification

Run `./Tests/CoastView/Run.ps1`, `./Tests/CoverView/Run.ps1` and `./Tests/Revisit/Run.ps1`. Compare the marked lens, position and event cutoff after visiting the same place at a later tick. Keep the missing-footage case in the comparison.

## A Ripple in the Light verification

Run `./Tests/CoastView/Run.ps1`, `./Tests/ContactView/Run.ps1` and `./Tests/CoverView/Run.ps1`. Compare struck and missed lights and both movement directions. Use `./Scripts/VerifyReach.ps1 -Windows $Windows` for the packaged recording and `./Scripts/VerifyObservation.ps1 -Windows $Windows -Route Frond` for visible support. Run `./Tests/ReedClean/Run.ps1` to verify the switch between viewing and evidence.

## When the Hand Opens verification

Run `./Tests/ContactView/Run.ps1`, `./Tests/CoverView/Run.ps1`, `./Tests/FrondFollow/Run.ps1` and `./Tests/FastForward/Session.ps1`. Use `./Scripts/VerifyObservation.ps1 -Editor -Route Frond` for the join in Sea 71003 or replace `-Editor` with `-Windows $Windows` to check a package. Use `-Route Camera` for the opening and replay.

Start from a clean checkout. Run `./Tests/FastForward/Verify.ps1 -Phase Check -Tag Pace121` to prepare independent native references. Reserve an idle machine for `-Phase Run` with the same tag. For the packaged game supply `-Windows $Windows -ExpectedSHA256 $Hash` with the inner Shipping executable's SHA-256. The test runs two ordinary seas at each speed and checks every recorded endpoint, including an interrupted advance. Keep missed speed targets in the results.

The [10.7 review](Review107.md) retains the verified 10.6 runtime, Windows package and schema 106001. Its [reproduction instructions](Review107.md#reproduce) cover the matched frame, native, observer and save checks.

[Return to Lumenlife](../README.md) · [Observer guide](Guide.md) · [Intelligence experiments](Intelligence6.md)

## Build on Windows

Use an installed Unreal 5.8 engine with C++ support and Visual Studio 2022 C++ tools. The tested setup used MSVC 14.44 and Windows SDK 10.0.26100. For the Unreal build, make sure UnrealBuildTool can locate the .NET Framework SDK (NetFxSDK 4.6 or later). The clean editor build used 4.6.2. The standalone C build does not need this component. From a short project path run these commands in PowerShell.

```powershell
./Scripts/BuildCore.ps1 -Test
./Scripts/Wild.ps1 -Count 64
./Scripts/Hunt.ps1 -CheckOnly
./Scripts/Build.ps1 -Phase Compile
./Scripts/Build.ps1 -Phase Package
./Scripts/Build.ps1 -Phase Run
./Scripts/Build.ps1 -Phase Proof -Tag wild -Extra @('-LumeWild') -Width 1440 -Height 810
./Scripts/Build.ps1 -Phase Proof -Tag lesson -Extra @('-LumeLesson') -Width 1440 -Height 810
./Scripts/Build.ps1 -Phase Gallery -Tag gallery90 -Width 3840 -Height 2160
./Scripts/Build.ps1 -Phase Proof -Tag Explorer90 -Extra @('-LumeExplorer') -Width 1280 -Height 720
./Scripts/VerifyDawn.ps1 -Editor -Tag EditorDawn90
./Scripts/VerifyAudio.ps1 -Editor -Tag EditorAudio90
./Scripts/Build.ps1 -Phase Release -Tag release90 -Width 1920 -Height 1080
./Scripts/VerifySocial.ps1 -Windows "$PWD/Saved/Package/Windows" -Tag Release90Memory
./Scripts/VerifyDawn.ps1 -Social -Windows "$PWD/Saved/Package/Windows" -Tag Release90SocialDawn
./Scripts/VerifyDawn.ps1 -Windows "$PWD/Saved/Package/Windows" -Tag Release90Dawn
./Scripts/VerifyAudio.ps1 -Windows "$PWD/Saved/Package/Windows" -Tag Release90Audio
./Scripts/Verify6.ps1 -Explorer -Windows "$PWD/Saved/Package/Windows" -Tag Release90UI
./Scripts/Verify6.ps1 -Light -Windows "$PWD/Saved/Package/Windows" -Tag Release90Proof
./Scripts/Verify6.ps1 -Wild -Bench -Windows "$PWD/Saved/Package/Windows" -Tag Release90Bench
./Scripts/Verify6.ps1 -Wild -Bench -Audio -Windows "$PWD/Saved/Package/Windows" -Tag Release90Mixer
```

The default installation path is C:\Program Files\Epic Games\UE_5.8. Use the Engine parameter of Build.ps1 to point at a different installation. The default archive is `Saved/Package/Windows`. Use `-Archive` to choose a different destination. The editor module depends on the static library built by BuildCore.ps1. Compile rebuilds the library automatically. The generated material and audio assets are included. To generate them in a new project copy, move its generated Content/Lumen assets out of Content before running the Assets phase after Compile. Keep any hand edits backed up. The material script intentionally preserves existing assets.

## Keep the primary checkout current

For every Windows release, run `./Scripts/Build.ps1 -Phase Release` in the primary checkout with the source you intend to tag. A build in a linked worktree writes its binaries there even if you point `-Archive` at the primary checkout. After merging worktree changes, repeat the release build in the primary checkout before tagging or pushing. A branch build can use `-Phase Compile` followed by `-Phase Package` in its own directory.

Release checks the project title, builds the native library and editor module, then packages the game. It compares the SHA-256 hash of `Binaries/Win64/Lumenlife-Win64-Shipping.exe` with the staged and archived game executables and checks for embedded checkout paths. It also runs the opening test through the staged launcher. The separate VerifyDawn command above runs the archived game directly.

- **From the repository**, [Play Lumenlife.cmd](../Play%20Lumenlife.cmd) opens `Saved/StagedBuilds/Windows/Lumenlife.exe`. The stage is refreshed by packaging even with a custom archive path.
- **From the Windows package**, `Lumenlife.exe` starts `Lumenlife/Binaries/Win64/Lumenlife-Win64-Shipping.exe`. The latter runs the simulation. Keep the whole package together so the game can load its cooked content and supporting libraries.
- **For distribution**, archive the complete Windows package outside Git. The root build products, staged files and world saves stay local.

## Second Nature

Launch **Start Second Nature.cmd** or add `-LumeSocial` to a normal launch. The **B** option in the Home menu also starts a new social world. Use **Meet Otis.cmd** or `-LumeOtis` to open the memory display in Sea 709 at tick 1,744. The ordinary wild controls and original showcases retain their existing rules.

- **Simulation.** The 13.9 client allocates `ll_size()` bytes for each world. `ll_init_social` starts a fresh social ecology. The ordinary `ll_init_wild` continues to reproduce the historical surveys. Social records travel with living animals when slots are compacted. The extra state takes 164,868 bytes per full context. [SocialMemory.c](../Tests/SocialMemory.c) checks fading, independent directions, eviction, transfers, inheritance, slot reuse, extinction, new founders, byte-identical histories and isolation during observation.
- **Experiments.** Follow [Recognition](Recognition.md) for the matched learning task and natural re-encounters. The [paired ecological checks](Data/9.0/Field/README.md) include all 1,024 new pairs, the fixed cutoffs and the reason social memory is optional.
- **Observer.** [VerifySocial.ps1](../Scripts/VerifySocial.ps1) routes pointer and keyboard events through Slate. It checks an earlier view before a drain, an expired record, enlarged panes, a dead animal and a new era. It checks [encounter history](FamiliarFaces.md) from both perspectives and requires 27 distinct fresh images and two verified saves under an isolated user folder. Add `-Width 1280 -Height 720` to test a smaller display. With `-Editor` it runs on the compiled editor module.
- **Time and saves.** Memory is read directly from the current context or reconstructed from a retained checkpoint no more than 159 ticks earlier. Schema 129001 records the rule ID, policy, original world bytes and checksums for the world, tide, memory, rules, body and lights. Restore reruns from the seed under the recorded rules and verifies the reconstructed result before accepting the world. Keep earlier versions and their saves separate.
- **Timings.** Run `./Scripts/BenchSocial.ps1 -Windows "$PWD/Saved/Package/Windows" -Baseline "$PWD/Saved/FirstLight83/Windows" -CheckNative -ReversePair -WatchLoad` on an idle machine. The 8.3 build has no quarter-speed benchmark flag, so that pair uses the current build with ordinary wild rules as the control. Leave out `-Baseline` to use the current ordinary rules at every speed. Use a fresh tag for another run. `-WatchLoad` waits up to two minutes before each trial and samples for competing jobs once a second. `-ReversePair` switches which version runs first. `-Speeds 1,3` limits the run to those two settings. Add `-ReportOnly` to check existing records. With `-CheckNative`, run BuildCore with `-Test` first. Its standalone simulation advances each sea without rendering and supplies the expected world, tide and memory checksums.

## Learn more

After compiling the editor, check the six diagrams in both ordinary and Second Nature seas. These checks run with sound disabled.

```powershell
./Scripts/Build.ps1 -Phase Proof -Tag Learn720 -Extra @('-LumeLearnProof') -Width 1280 -Height 720
./Scripts/Build.ps1 -Phase Proof -Tag LearnSocial -Extra @('-LumeLearnProof','-LumeSocial') -Width 1920 -Height 1080
./Scripts/Build.ps1 -Phase Proof -Tag LearnWide -Extra @('-LumeLearnProof') -Width 2560 -Height 1080
```

[LearnProof.cpp](../Source/Lumenlife/LearnProof.cpp) uses the HUD's hit rectangles and the stage's key handler. It checks opening, switching topics, undoing an experiment, closing and returning to a paused decision, fast live play, rewind, the atlas, research and a playing lesson. The proof compares the world, tide and social memory hashes, the focused Lume and the cursor. In a Second Nature sea it also checks that the inspector offers F10 and that F10 cannot open social memory while a diagram is active. The lesson replay has its own playback clock.

[CheckLearn.ps1](../Scripts/CheckLearn.ps1) requires 28 fresh captures including six light-history views, checks the dimensions, compares the diagram region of each experiment before and after and rejects world saves. Inspect the pictures under `Saved/Checks/<tag>/Learn-<run>/Saved/Learn`. The [lesson guide](Learn.md) links the examples to their data and references.

## First Light

Normal launch enters a wild sea from orbit. **Meet Brin.cmd** supplies `-LumeSeed=709`. To go straight to tick zero, add `-LumeSkipIntro`. Use `-LumeBegin` for the classic Sorrel and Vali sequence.

[VerifyDawn.ps1](../Scripts/VerifyDawn.ps1) checks one isolated game run. It compares the title, all five lines in orbit, the plunge and both neural views with the same moments hidden by H. It also checks the paused view, then crosses the end of the film on a deliberately long frame. Both Enter from orbit and Escape from a paused decision must reproduce the same focus and both world hashes through tick 301. The default sea has an independent reference at tick 277. Try `-Seed 71044 -Width 2560 -Height 1080` to follow a different animal. Images and the verification record go under `Saved/Checks/<tag>/Dawn-<run>/Saved/Dawn`.

The in-game [visualisation](../Source/Lumenlife/FirstMind.inl) displays a selection of actual connections. Pulse timing illustrates a decision over six ticks. Inputs, memory, motor commands, weights, prediction error and the size of the recurrent update come from the same animal. The native [Origins test](../Tests/Origins.c) checks the decision snapshot against the controller and verifies that reading it leaves both hashes intact.

To capture the wild opening, run these commands after Compile. The capture writes 1,230 frames at 30 fps under `Saved/Overture`. The wild preview ends at 39 seconds and fades the existing First Tide and underwater recordings just before the live mixer takes over. The classic tour shares this output folder. Keep earlier takes elsewhere.

```powershell
./Scripts/Build.ps1 -Phase Tour -Tag FirstLight -Width 1920 -Height 1080 -Extra @('-LumeWild','-LumeSeed=709')
./Scripts/EncodeOpening.ps1 -Wild -Encoder 'ffmpeg'
```

For a fragmented MP4 written from the encoder’s standard output, add `-Stream` with PowerShell 7.4 or later.

## The Sounding Sea

Open **Listen to the sea.cmd** in the Windows folder or start the game with `-LumeMix -LumeSeed=709`. The mix panel opens over the wild sea. Use F9 to close it. See [controls and film levels](Guide.md#audio).

### Rebuild the audio

The [four performances](../Tools/Audio/Score.md) and [nineteen effects](../Tools/Audio/LifeSounds.md) come with local Node.js renderers. These checks compare the renders in memory with the shipped source masters.

```powershell
node Tools/Audio/render-life.cjs --check
node Tools/Audio/render-score.cjs --check
node Tests/Audio.cjs --self-test
```

To regenerate a master, run the corresponding renderer without `--check`. Back up the affected `Content/Lumen/S_*.uasset` outside Content and run `./Scripts/Build.ps1 -Phase Sound -Tag AudioImport` after Compile. The Python commandlet checks the source formats, preserves existing assets and imports missing waves. Check for `LUMEN_SOUND_OK`. The three long wild selections prime their first chunk on load. The short crossing, effects and classic waves use inline data. No renderer or source WAV is needed at runtime.

### Check real output

[VerifyAudio](../Scripts/VerifyAudio.ps1) launches the standalone game with the audio mixer active. Allow about three and a half minutes of playback plus startup. The test registers a listener on the game’s main output submix and mutes hardware playback. It uses an isolated user folder, ignores saved audio preferences and makes no world saves. No system or microphone recording is involved. The visual checks in Verify6 continue to run with sound disabled. Add `-Audio` to a live benchmark to include mixing with muted output.

- **Sequence.** The native test runs 64 half-hour sessions with the real selector. It verifies gaps, no repeated choice until all five have played, no immediate repeat across cycles, and interruption by a film. The test also pauses the selector and requests a different piece. These are accelerated decisions without waveform playback.
- **Mixer.** The standalone run opens F9, samples the live music, pauses, tests mute while changing speed, advances through the other four pieces and drops each group to zero. Three held seeks must stay silent. Moving through the recorded ticks must produce a birth and two exchanges, with the original world and tide hashes on return. The wild crossing plays to completion. A replay isolates the short score before testing an early exit. Classic 306 checks the descent, Hal’s crossing and the first shared shelter. A final visit to Sea 709 checks the isolated opening music, silence during a paused decision, the gap before the live cue and an early skip.
- **Evidence.** Under `Saved/Checks/<tag>/Audio-<run>/Saved/AudioProof`, inspect `Mix.png`, `Mix.wav`, `Sections.csv`, `Assets.csv`, `Levels.csv` and `Verified.txt`. Replay the independent checks with `node Tests/Audio.cjs <folder>`. The script requires a fresh record, matching channel counts, durations and loop flags, audible contacts after a mono fold, quiet windows and at least 3 dB of sample headroom. These readings apply to the captured submix before speaker processing.

## A Sea of Lives

Run **Explore Willa.cmd** or add `-LumeFamily` to open the tree in Sea 709 at tick 9,600. Use an isolated `-UserDir` for experiments. Normal 13.9 saves live under `Worlds139`. Proofs use `ProofWorlds139` and never need an earlier save directory.

`BuildCore.ps1 -Test` includes two relevant native checks. **Lives** compares the observer against direct scans of four seas, with batched stepping, a one-tick life, slot reuse, a rejected callback and over a million generated IDs. Run `./Intermediate/Native/Lives.exe 7` separately to follow wild seed 72001 for seven simulated days. **Population** checks the step graph, first peak, line totals, trait bins and exact changes, including population changes that cancel on the same tick.

`Verify6.ps1 -Explorer` exercises routed Slate keyboard and pointer events with the normal game clock and a separate proof world. It checks the family filters, tracking, population drill-down, clip return, saving a past moment, restoring, editing text and closing enlarged panes. The script requires a fresh completion record and 23 distinct, correctly sized captures. The Slate views also pass a navigation strip and text check. Repeat with `-Width 3440 -Height 1440` or another size and a new tag. For a visual review, look under `Saved/Checks/<tag>/Explorer/Saved/Explorer`.

To profile a long history, add `-Measure` to the Shipping explorer command or add `'-LumeMeasure'` to the editor proof's Extra array. The test constructs 50 synthetic lines of 3,000 generations each outside the simulation. It times one first opening, then 20 repetitions of opening, filtering, changing page and building the population display. `Menu.csv` records CPU time through Slate's first paint. These measurements include building the controls and exclude GPU presentation and physical input latency.

## Living Light

The v8 materials are included in the project. To regenerate just the graphics in a working copy, move the affected `Content/Lumen/M_*8.uasset` files to a backup directory outside Content, then run `./Scripts/Build.ps1 -Phase Light -Tag optics`. A repeat run preserves existing graphs. Look for `LUMEN_LIGHT_OK` and check how many assets were built. The commandlet's Python runs only in the editor.

- **Anatomy.** `LivingTissue.py` interprets a second UV channel on the shared skin and glass meshes. The first coordinate distinguishes mantle, plate, sole, fin, bell and contact patches. The second contains local thickness, surface relief or moisture. Both mesh creation and vertex updates supply these values.
- **Habitat.** `LivingSea.py` gives the bell and water column a shared clock. Wetness varies with elevation and rain. The water mesh sends signed depth and wake strength through UV0. The original Living Light build used opaque water. Discovery uses Single Layer Water with a reflection driven by the directional light. The earlier experiment remains available with `-LumeLagoon`.
- **Framing.** The wildlife camera scores lines of sight at contact and holds its choice for the replay. A return pursuit tries to keep each animal on the same side. The labels for two simultaneous transfers remain independent. The photography shortcut leaves the same replay in control.

### Reproduce the views

The `Gallery` phase takes nine native-resolution stills and writes `Gallery.csv`. The packaged executable accepts `-LumeCapture -RenderOffscreen -NoSound -windowed -ForceRes -ResX=3840 -ResY=2160`. Use a separate `-UserDir` for each proof. A new subdirectory under `Saved/Gallery` contains the images and record. Verify that directory with `./Scripts/CheckGallery.ps1 -Gallery <folder>`. Supply `-Reference <second-folder>` to compare viewed times, identities, camera position, lens angles and both hashes. Specify the width and height if using a different resolution.

`Verify6.ps1 -Light` runs the crossing twice with storm and calm weather, the orbital opening, all wild views, the classic lesson, the unattended observer including a clean photo and the shelter film. All run offscreen with sound disabled. The checks use the normal simulation and the package's own save and replay paths.

### Compare performance

Run this separately from compiling, capturing and other demanding work. Both directories should contain the corresponding Windows build. The previous release is the local timing reference.

```powershell
./Scripts/BenchLight.ps1 -Baseline "$PWD/Saved/FirstLight83/Windows" -Windows "$PWD/Saved/Package/Windows" -Tag Compare90
./Scripts/Verify6.ps1 -Wild -Bench -Showcase -Width 2560 -Height 1440 -Windows "$PWD/Saved/Package/Windows" -Tag Showcase90
```

The first command alternates which build goes first across three pairs per speed. `Saved/Checks/Compare90.csv` contains the summaries. Each game run writes its own 720 intervals. The script compares simulation state, tick, population range, resolution and detail, and checks the ecology hash across all runs that report it. Use `-ReportOnly` to recheck existing results. The simulation advances in fixed steps. The live orbit and its damping respond to elapsed time, so the views can differ slightly between runs. Use the gallery for repeatable camera positions.

## Checks

- **The Long Watch** uses PowerShell 7, Node.js and the same MSVC and SDK tools as the core. The [full study](LongWatch.md#repeat-the-experiment) generates the data for the in-game pages under `Saved/Hunt`. The game builds directly from the archived `Source/Lumenlife/HuntResults.h`. The native test replays wild seed 306 with probes and checks both hashes.

- **Wild shores** use `ll_init_wild`. Run `./Scripts/Wild.ps1 -CheckOnly` for the short mechanism and replay checks. The full command above produces `Saved/Wild/Wild-70001-64-12.csv`. Compare its lines to [the 64 archived results](Data/7.0/Wild.csv). See [simulation rules](Tide.md).
- **Wild proof** captures 23 views. It checks the atlas, stepping, highlights, the rewind limit, four autosaves, restoration and a same-seed restart in Sea 709. It then reconstructs Sea 71044, checks both same-tick return drains, cycles all three study pages, plays Tara and Eos in order and returns to Sea 709. Success writes `Wild/Verified.txt` with both hashes. The proof uses a separate `ProofWorlds139` directory. Keep the default proof seed because arbitrary worlds may lack specific encounters. The `-Wild` switch to Verify6 adds this proof to the earlier Shipping checks. For benchmarks the live scene uses wild seed 709. Add `-LumeClassic` to `-LumeBench -LumeLive` to measure the older scene.
- **Play shortcuts** are copied next to the packaged executable by the Package phase. Ordinary launch picks a random seed. `-LumeSeed=709` starts the same wild sea at the beginning. `-LumeAtlas` starts at ten minutes with the atlas open. `-LumeHunt` opens Tara's pursuit log at tick 40,789. No network connection is needed.

- **What Zora kept** runs the native fork regression as part of BuildCore -Test. `./Scripts/Intelligence.ps1 -Test Replay` runs it independently. See Intelligence6.md for all comparisons. Verify6 checks the shipping build in isolated user folders. Use `./Scripts/Verify6.ps1 -Bench -Baseline 'C:\path\to\Lumenlife-5'` to run the paired benchmarks.

- **Classic opening** starts with T during play or with `-LumeBegin` on launch. Ordinary launch starts a fresh wild sea. The benchmark and capture switches default to Landfall for comparison with prior builds. Add `-LumeBegin` to test the first act. For instance, `./Scripts/Build.ps1 -Phase Proof -Tag first -Extra @('-LumeBegin')` captures 32 observations from orbit through the first crossing. `-Phase Tour -Extra @('-LumeBegin')` writes 1,230 game frames to Saved/Overture, including two seconds after the handoff. Encode them with Scripts/EncodeOpening.ps1 and a local FFmpeg executable. The packaged build accepts the same `-LumeBegin` flag alongside `-LumeProof`, `-LumeBench` or `-LumeTour`.

- **Core** runs the C engine at 16 Hz with a strict floating point environment, independently of the host rendering thread. Origins checks the first two meals, birth, mutual exchange, handoff and landing directly against simulation events. The Coast test checks seed 306 at the original landing, across the first step and after 10 minutes. It verifies deterministic continuation after copying a complete simulation.
- **Civilisation** uses `./Scripts/Build.ps1 -Phase Proof -Tag site -Extra @('-LumeCiv')`. A save and load, a pinned replay beyond five minutes, named carrier and guest, the keyboard shortcuts, field notes and title all have checks. Use `-Phase Tour -Extra @('-LumeCiv')` to write 720 game frames under Saved/CivReel. Scripts/EncodeWeave.ps1 takes a local FFmpeg executable. The shipping executable accepts the same -LumeCiv flag alongside -LumeBench, -LumeTour or -LumeProof. With no diagnostic flags, -LumeCiv starts the film directly.
- **Continuity** uses `./Scripts/Continuity.ps1 -Archive41 C:\path\to\Lumenlife-4.1-Source.zip`. It needs the trusted 4.1 source archive. It compiles the common state probe against both versions under Saved/Continuity and compares seed 306. The shared fields stay identical through tick 4,139.
- **Learning study** runs with `./Scripts/Study.ps1`. Add `-CheckOnly` for a quick verification or `-ReportOnly` to summarise the supplied observations. The earlier 4.1 archive retains the native versus WebAssembly compatibility checks for that version.
- **Watch** exercises twelve simulated minutes of hands-off viewing before issuing any observer action. Run `./Scripts/Build.ps1 -Phase Proof -Tag watch -Extra @('-LumeWatch')` or supply `-LumeWatch` to the offscreen Windows build with an isolated `-UserDir`. This diagnostic writes a test save. It checks journal, family, weather, replay, saving, loading, hit targets and return to live. The 31 observer views include quiet play, family history and the named coast. A separate F8 capture checks a clean photograph and restoration of the controls.
- **Proof** runs the offscreen editor game and produces eight standard views, a startup title, four storm views, two live walking views and a verified round trip through save and resume. Run `./Scripts/Build.ps1 -Phase Proof -Tag pass1`. Use `node Tests/Frames.cjs pass1` with pngjs installed for simple exposure checks and optional comparison with a second tag. Simulation hashes should stay identical across visual changes.
- **Bench** uses a 90-frame warmup and 720 timed frames. Add `-Extra @('-LumeLive')` for a busy 10× run with a moving camera and live brain panel. Results measure the time between game ticks including waiting for rendering. They do not isolate GPU execution. For the packaged game use `-LumeBench -RenderOffscreen -NoVSync -NoSound -windowed -ForceRes -ResX=1920 -ResY=1080` with a distinct `-UserDir` for each test. The full profile uses 100% resolution with TSR. Automatic 3× and 10× play request 87% and 75% respectively. Use `-LumeNative` to force the full profile, `-LumeFullGeometry` to include remote off-camera geometry or `-LumeCalm` to disable weather. Combine `-LumeLive` with `-LumePace1` or `-LumePace3` for slower comparison runs.
- **Tour** records 648 in-engine frames. Scripts/EncodeTour.ps1 combines them with the supplied Lumenlife masters using a local FFmpeg executable. The editor writes Saved/Reel. The packaged game accepts `-LumeTour` with the same offscreen switches. Use EncodeTour's Reel parameter to specify its capture directory.
- **Gatherings** is an offline observer for local births, teaching and contact. `./Scripts/BuildCore.ps1 -Survey` compiles the instrumented program, produces two CSV files in Saved/Survey and runs the event queries using Node.js. It only reads simulation events.

## A Face in the Shoal verification

Run these in PowerShell 7 after compiling the editor. Use a new tag for each proof. The camera check compares opening and skip, selection, manual takeover, return from the atlas, a clipped replay, a photograph and a fractional cursor. The Explorer check measures neighbouring controls through press and release.

```powershell
./Tests/WatchView/Run.ps1
./Tests/JustNow/Run.ps1
./Tests/Portrait/Run.ps1
./Tests/CreatureSound/Run.ps1
./Scripts/Build.ps1 -Phase Proof -Tag Camera120 -Width 1280 -Height 720 -Extra @('-LumeWatchView','-LumeSeed=709')
./Scripts/Build.ps1 -Phase Proof -Tag Explorer120 -Width 1920 -Height 1080 -Extra @('-LumeExplorer')
node Tests/ExplorerStability/Check.cjs Saved/Explorer/Stability.csv
```

## A Taste for Light verification

See the [Windows measurements](Performance112.md) for the live clock, frame-time warnings and the tested build. The [production replay](TasteField.md) covers the 48 study seas.

**Home → J** or `-LumeTaste` starts a Two Lights experiment. **Meet Bram.cmd** or `-LumeBram` opens a paused rule 112 sea at tick 1,001. The native rule uses a mutually exclusive part of the social memory storage. The 2,837,384-byte simulation context stays the same size. The food checksum is independent of the inherited hand checksum. Rule 112 saves carry both. Ordinary wild remains the default.

Verify the live rule with the [mixed histories](MealField.md) and checks below. Use `-Frozen` on TasteCore in a full checkout to compare with the original research build. Use `-Phase Long` on TasteReplay for the two-hour restore. The Taste proof visits the real menu, compares the first grain and the later fleck, inspects hand growth, rewinds, saves to the isolated proof profile and resumes after a restart.

Keep the archive of the existing rule 110 trajectories separate from the projected meal returns. Check the recorded generation and creation era for every moved light and the order of contacts on a shared tick. Use PowerShell 7 and set `$Windows` to the packaged Windows directory.

```powershell
./Tests/LightMeals/Run.ps1
./Tests/MealCore/Run.ps1
./Tests/MealAudit/Run.ps1
./Tests/MealField/Run.ps1
./Tests/MealRecord/Run.ps1
./Tests/MealView/Run.ps1
./Tests/ShoreReplay/Run.ps1 -Meals
./Tests/TasteCore/Run.ps1
./Tests/TasteField/Run.ps1
./Tests/TasteReplay/Run.ps1
./Tests/TasteView/Run.ps1
./Scripts/VerifyStudy.ps1 -Study Taste -Windows $Windows -Tag Taste
./Scripts/VerifyStudy.ps1 -Study Taste -Windows $Windows -Tag TasteLarge -Width 1280 -Height 720 -Large
./Scripts/VerifyStudy.ps1 -Study Taste -Windows $Windows -Tag TasteWide -Width 2560 -Height 1080
./Scripts/VerifyStudy.ps1 -Study Meals -Windows $Windows -Tag Meals
./Scripts/VerifyStudy.ps1 -Study Meals -Windows $Windows -Tag MealsLarge -Width 1280 -Height 720 -Large
./Scripts/VerifyStudy.ps1 -Study Meals -Windows $Windows -Tag MealsWide -Width 2560 -Height 1080
```

## Happy Accidents verification

Run these in PowerShell 7 from the project root. Set `$Windows` to the packaged Windows directory. The [replay study](Guide.md#happy-accidents) uses the existing rule 110. The contact tests regenerate the two sets of frames from recorded starts and compare all four arms. The family test checks cancellation, a rewound host world and all ten birth dates. The Shipping check goes through Home and tests the controls in an isolated profile.

```powershell
./Tests/TipLine/Run.ps1
./Tests/TipContact/Run.ps1
./Tests/TipOracle/Run.ps1
./Tests/TipTrials/Run.ps1
./Tests/TipView/Run.ps1
./Tests/ShoreReplay/Run.ps1 -Tips
./Scripts/VerifyStudy.ps1 -Study Tips -Windows $Windows -Tag Tips
./Scripts/VerifyStudy.ps1 -Study Tips -Windows $Windows -Tag TipsLarge -Width 1280 -Height 720 -Large
./Scripts/VerifyStudy.ps1 -Study Tips -Windows $Windows -Tag TipsWide -Width 2560 -Height 1080
```

## The Living Blueprint verification

Run the native and standalone checks before packaging. The [family recording](BlueprintField.md) is Working Shore rule 100. The separate inheritance replay uses native rule 110. The two neutral arms, 11001 and 11002, respectively fix the instruction at zero and suppress the effects of inherited changes. The [catalogue fixtures](../Tests/FoodCatalogue/README.md) label existing lights on test copies.

Use **Meet Yael.cmd** or `-LumeYael` to start on the measured grip. For a new rule 110 sea, choose **Home → E** or launch with `-LumeEndlessForms`. Each life adds a 16-byte birth record in this rule. The save adds a checksum of the growth instructions. Both neutral arms stay outside the player save format.

```powershell
./Tests/BlueprintCore/Run.ps1
./Tests/Growth/Run.ps1
./Tests/GrowthView/Run.ps1
./Tests/FoodCatalogue/Run.ps1
./Tests/BlueprintField/Run.ps1
./Tests/BlueprintReplay/Run.ps1
./Tests/BlueprintView/Run.ps1
./Tests/ShoreReplay/Run.ps1 -Blueprint
./Scripts/VerifyStudy.ps1 -Study Blueprint -Windows $Windows -Tag Blueprint
./Scripts/VerifyStudy.ps1 -Study Blueprint -Windows $Windows -Tag BlueprintLarge -Width 1280 -Height 720 -Large
./Scripts/VerifyStudy.ps1 -Study Forms -Windows $Windows -Tag Forms
```

Set `$Windows` to the packaged Windows folder or replace `-Windows $Windows` with `-Editor` after compilation. The proof uses isolated files. It cancels a reconstruction, reopens the family, checks the pre-movement pose, changes the comparison and returns to the same fractional cursor. The live view must hide the later release that the independent recording can show.

The Forms check enters the experiment, opens a family on rewind, checks the growth comparison, saves Yael with a loaded hand and restarts. Loading the save must reproduce the release and Silva's birth. The [paired field study](BlueprintField.md#what-happened-when-growth-was-inherited) reports the gain and loss counts and the unresolved ecological checks.

Run `./Tests/BlueprintReplay/Run.ps1 -Phase Long` separately for the standalone two-hour test. At ticks 9,600 and 115,200 it checks a manual save against its re-export from a fresh clock. The restored clock revisits ticks 115,199 and 110,400, returns to the present and continues to 116,080. The independent path checks every admission and death.

## The Weight of a Reed verification

Run `./Scripts/BuildCore.ps1 -Carry` to locate the two recorded carries. Use `-LumePippa` or `-LumeGale` to open one on pause. Use `-LumeLoad` for a new experimental body study. The [mechanics](BodyMechanics.md) and [player guide](Guide.md#the-weight-of-a-reed) describe what changes.

```powershell
./Tests/ShoreCore/Run.ps1 -Body101
./Tests/Body101/Run.ps1
./Tests/Family101/Run.ps1
./Tests/ShoreReplay/Run.ps1 -Birth
./Tests/BodySelection/Run.ps1 -Verify
./Tests/BodySelection/Run.ps1 -Phase Check
./Scripts/VerifySiblings.ps1 -Bodies -Windows $Windows
```

The last check needs the packaged Windows folder. It visits the family of Penn under the original rules and both recorded carriers in the body study. The proof uses a fresh profile, saves Gale during a carry, checks an actual later birth, restarts the study and restores the earlier state. The [field report](BodySelection.md) explains the loss of shared shade and the decision to keep these rules in the separate study.

### 10.1 performance

The [matched native checks](Data/10.1/Performance/Hot.csv) stayed inside the 20% limit at both repetition counts. These are short, warm steps from the same body and material inputs, with and without a load. The [24 offscreen Shipping launches](Data/10.1/Performance/Frames.csv) had no detected overlap. The [two-order comparisons](Data/10.1/Performance/Summary.csv) with 10.0 changed p95 by +0.60% in busy ordinary 1×, −0.22% in busy Second Nature 1× and −1.08% in busy Working Shore ¼×.

Within 10.1 the body study took 5.14% longer at p95 than Working Shore at busy ¼× and 6.66% longer at busy 1×. The quiet 10× comparison exceeded the 10% target at +27.57%. The body study had 30–36 animals there, compared with 3–7 in Working Shore. The difference includes changes in population and camera. These fixed-step tests cannot establish sustained live playback.

Use a quiet host, a fresh tag and the preserved 10.0 and 10.1 packages. The [runner](../Tests/Performance101/Run.ps1) verifies the executable and input hashes before timing. Keep both packages and the source revision unchanged for all four steps.

```powershell
./Tests/Performance101/Run.ps1 -Tag Compare101 -Load -Stage Seal -Windows $Windows -Baseline $Windows100
./Tests/Performance101/Run.ps1 -Tag Compare101 -Load -Stage MeasureNative
./Tests/Performance101/Run.ps1 -Tag Compare101 -Load -Stage MeasureFrames
./Tests/Performance101/Run.ps1 -Tag Compare101 -Load -Stage Report
```

## Cities of the Tide verification

Use **F7 → J** to [follow a traveller](Guide.md#journeys). The live map reads the current Places book. The recording reconstructs ordinary Sea 71014 from the seed and checks 11 pairs of world and tide hashes and all 28 local shade receipts from enrolment through tick 23,203. Its 15 temporary checkpoints use 42,499,200 bytes. The [native replay](../Tests/JourneyStudy/Journeys.cpp) checks all 2,627 positions across eight clips. The map itself occupies 3,096 bytes, excluding the shared tracks, sparse holds and scratch space.

```powershell
node Tests/Districts/Check.cjs
node Tests/Districts/Tables.cjs
./Tests/Settlement106/Run.ps1 -Phase Check
./Tests/RouteEvidence/Run.ps1 -Phase Check
./Tests/Footprint/Run.ps1 -Phase Check
./Tests/Footprint/Run.ps1 -Phase Fixtures
./Tests/Districts/Run.ps1
./Tests/JourneyStudy/Run.ps1
./Tests/DistrictView/Run.ps1
./Tests/ShoreReplay/Run.ps1 -District
./Scripts/VerifyStudy.ps1 -Study District -Editor
```

For Shipping replace `-Editor` with `-Windows $Windows`. The proof starts on a rewound cursor. It checks a live journey, cancellation, returning to the recording, both directions, a one-tick step, the empty map and the original camera, focus, time, pause state and selected page. No study writes a player save.

The [fixed locations](Districts.md) and [interruption tests](Settlement106.md) use the same six pairs. The first study counts traffic in existing records. The second recreates each change on fresh copies, keeps the history before intervention identical and repeats with fixed arrivals. Four comparisons had a full 120 seconds of follow-up. None reached the predeclared loss of 480 body-ticks in the other district. The other two ended after 168 ticks.

The [independent route reader](Routes.md) reproduces the archived stay intervals and checks 24,093 positions. To repeat the [coverage checks](Data/10.6/Footprint/Protocol.md), run `./Tests/Footprint/Run.ps1 -Phase Replay -Verify`. This replays two historical seas. Each instrumented world must match the unobserved control across all 2,833,280 bytes.

The [eight comparisons with 10.5](Data/10.6/Performance/Summary.csv) ranged from −2.16% to +1.93% in paired p95 frame time. The [launch table](Data/10.6/Performance/Frames.csv) preserves four rejected runs from two pairs where other activity was detected. All 32 accepted launches matched the reference endpoints. The scenes cover the four playable modes outside the map.

## What Survives verification

Run these checks from the repository root. The [historical checks](../Tests/Renewal/README.md) preserve the older site and vacancy definitions. The [archive reader](../Source/Lumenlife/RenewalArchive.h) verifies each mark against its world, tide and social hashes and retains only the short ranges needed for playback. The live Places reader takes one 70,188-byte scratch record and keeps four bytes of flags per observed placement. It uses the existing replay window and leaves the saved context unchanged.

```powershell
./Tests/BindingCore/Run.ps1
./Tests/ShelterStudy/Run.ps1
./Tests/RenewalView/Run.ps1
./Tests/ShoreReplay/Run.ps1 -Renewal
node Tests/Renewal/Check.cjs
node Tests/Renewal/Fixtures.cjs
./Tests/Renewal/Run.ps1 -Phase Timeline -Check
./Tests/Renewal/Run.ps1 -Phase Placement -Check
./Tests/Renewal/Run.ps1 -Phase Pilot -Check
./Tests/ServiceEvidence/Run.ps1 -Phase Check
./Tests/ServiceEvidence/Run.ps1 -Phase Fixtures
./Tests/ServiceEvidence/Run.ps1 -Phase Cases -Verify
./Tests/ServiceEvidence/Run.ps1 -Phase Compare
node Tests/Renewal/Audit.cjs Notes/Data/10.5/Service
./Tests/Renewal/Run.ps1 -Phase Guests -Check
./Scripts/VerifyStudy.ps1 -Study Renewal -Editor
```

For Shipping use `-Windows $Windows` instead of `-Editor`. The proof enters a live history in Places, cancels a read, reopens, verifies the event on either side of Finn’s death, follows the later join and checks the 2,067-tick vacancy. Closing must restore the exact selected visit, history page, camera, time, focus and pause state.

The [independent replay](Service.md) follows both ordinary sites and the social vacancy. It compares 3,074 releases, 1,109 changes to links and 185,064 shade increments with a second reader. The controlled placement exercise also reproduces all 18 rows, including the far side where a contact supplied no saving.

To repeat the full census, run `./Tests/Renewal/Extend.ps1 -Check` after the checked pilot above. Leave its executable and output together. Of 153,237 releases across 48 Working Shore seas, 414 moved the tip far enough while the centre stayed close. Three made new eligible joints on experimental copies. None yielded qualifying guest credit on the new placement in the next six seconds. This rule remains a [research experiment](../Tests/Renewal/README.md).

All [32 Shipping launches](Data/10.5/Performance/Frames.csv) matched the reference endpoints with no detected overlap. The [eight comparisons against 10.4](Data/10.5/Performance/Summary.csv) ranged from −1.94% to +1.18% in paired p95 frame time across the four playable modes. These scenes exclude the paused shelter viewer.

## The Short Crossing verification

Use **Home → H** to [follow a traveller](Guide.md#the-short-crossing). The [controlled courses](../Tests/Crossings/README.md) check moving with and without a load, use wear, breaks and repair. The [five site checks](../Tests/FootingStudy/Sites.c) verify the keys used in the game, including the different arrival ticks and full-clip energy totals. They read completed positions. The separate field test starts at movement input, so the reading for a completed position can have the next tick’s number.

```powershell
./Tests/FootingCore/Run.ps1
./Tests/Crossings/Run.ps1
./Tests/CrossingEvidence/Run.ps1
./Tests/CrossingEvidence/Run.ps1 -Phase Check
./Tests/ShoreReplay/Run.ps1 -Footing
./Tests/CrossingView/Run.ps1
./Tests/FootingStudy/Run.ps1
./Scripts/VerifyStudy.ps1 -Study Footing -Editor
```

Use `-Windows $Windows` in place of `-Editor` for Shipping. Check 1920 × 1080, 1280 × 720 with `-Large` and 2560 × 1080. The proof switches copies, checks each traveller, moves back before the first bearing and returns to the player’s fractional cursor without saving. Rules 104 and 10401 have no player save format. The caller’s native record uses 96,552 bytes. Temporary sampling takes 45,828 bytes plus scratch space when removing a traveller’s wear. The checkpoint size is unchanged.

The [full comparison against 10.3](Data/10.4/Performance/Summary.csv) matched the expected endpoints on all 32 accepted launches. Changes in p95 frame time ranged from −2.76% to +1.19%. The [raw runs](Data/10.4/Performance/Frames.csv) include the two launches repeated after overlap. These scenes measure the four playable modes. The experimental study uses a separate projector.

## Where Food Gathers verification

Use [Home → G](Guide.md#where-food-gathers) to check the six archived sites. `./Scripts/VerifyFlow.ps1 -Editor` runs the study after compilation. Use `-Windows $Windows` for Shipping. Check 1920 × 1080, 1280 × 720 with `-Large` and 2560 × 1080. The proof verifies the study clock, copy switch, feeding times, wet opening, downstream loss, rewind, menu and exact return to a fractional cursor. No world files should appear.

```powershell
./Tests/Screens/Run.ps1
./Tests/FlowCore/Run.ps1
./Tests/FlowEvidence/Run.ps1
./Tests/FlowEvidence/Run.ps1 -Phase Check
./Tests/ShoreReplay/Run.ps1 -Flow
./Tests/FlowView/Run.ps1
./Tests/DriftStudy/Run.ps1
```

The [physical fixtures](../Tests/Screens/README.md) cover current, geometry, release and a downstream loss. The [site check](../Tests/DriftStudy/Sites.c) reconstructs the same keys as the game and tests both paths against the unmodified simulation. Rule 103 runs in a separate projector and has no player save format. Its drift record takes 38,468 bytes and a temporary batch takes 28,200. A native world remains 2,833,280 bytes.

The [full Shipping comparison](Data/10.3/Performance/Summary.csv) with 10.2 used the [paired runner](../Tests/Performance102/README.md). The overlap monitor rejected both first attempts in quiet ordinary ¼×. The [raw table](Data/10.3/Performance/Frames.csv) includes these four launches and the replacements. All 32 accepted launches matched the expected endpoints. Paired p95 changes in the four playable modes ranged from −3.06% to +1.54%. The study projector itself was outside these fixed scenes.

## A Second Try verification

Use the [Sea 709 observations](Attempts.md) to check the example and the [practice archive](Practice.md) to reproduce the matched tests. Run `node Tests/Practice/Check.cjs` for the archived comparison. The 18-view proof below checks the three opportunities, their costs and outcomes, a step back to an earlier grip, a change of recipient in Sea 71002, a live search and a search at a fractional rewind cursor before the meal.

```powershell
./Tests/ShoreReplay/Run.ps1 -Lights
./Tests/AttemptControls/Run.ps1
./Tests/AttemptEvidence/Run.ps1 -Phase Check
./Tests/AttemptEvidence/Run.ps1 -Phase Anchors -Verify
./Tests/AttemptEvidence/Run.ps1 -Phase Swap
```

The encounter reader runs on a copy, in slices of up to 160 ticks. It verifies the endpoint against the selected world before returning up to 64 recent rows. A row uses 344 bytes on the tested Windows build. The temporary native tick record uses 50,228 bytes. Neither becomes part of the rewind ring or a saved world.

The [10.2 frame comparison](Data/10.2/Performance/Summary.csv) used the [short schedule](../Tests/Performance102/README.md) with `-Quick` on Seal. All 16 launches matched the expected endpoints. In busy Sea 91638 the paired p95 changes from 10.1 were −1.63% for ordinary wild and −1.00% for Second Nature at 1×, −0.61% for Working Shore and −0.20% for the body study at ¼×. These small differences cleared the regression check. Two orders give limited precision. The [table hashes](Data/10.2/Performance/Hashes.csv) use LF line endings.

## Within Reach verification

Run these checks from the checkout being tested. The native fixtures need PowerShell 7, Node and MSVC. The replay test compiles the game clock against a small file and container adapter. It tests both sides of the Sea 709 sweep, a non-front binding, corrupted records and save rotation. The observer checks use the same three encounters as the in-game viewer.

```powershell
./Scripts/BuildCore.ps1 -Test -CheckEndpoints
./Tests/ShoreCore/Run.ps1
./Tests/Body/Run.ps1
./Tests/Tools/Run.ps1 -At 709,10869,27,270,71002,13315,63,281,71028,23838,51,172
./Tests/ShoreReplay/Run.ps1
./Tests/ShoreView/Run.ps1
./Tests/WorkingShore/Run.ps1 -Phase Check
node Tests/ReedOutcomes/Check.cjs
```

Launch with `-LumeWorkingShore` to start the experimental rules directly. An ordinary launch still starts wild. Open Home and press V for the recorded encounters. The [guide](Guide.md#follow-a-reed) lists the controls. The [field comparison](WorkingShore.md) and [meal replays](ReedOutcomes.md) give separate reproduction commands.

After compiling, run `./Scripts/VerifyReach.ps1 -Editor`. For Shipping, point `-Windows` at the packaged Windows directory. Add `-Large` for the 200% panel test. Each run uses a fresh proof profile. The script checks screenshots, isolated preview controls, the live readback and its return to the original fractional cursor.

The [performance report](Performance100.md) covers raw tick costs, sustained live 10× and the two-hour restore. Use `node Tests/Performance100/NativeCheck.cjs --archive` to verify the paired native tables.

## 9.7 performance review

Run `./Scripts/BuildCore.ps1 -CheckEndpoints` to compare the current native simulation with the 9.7 reference game. It replays 37 distinct states across both wild ecologies, including the quiet and crowded scenes, a two-hour sea, its preceding tick and its continuation. It checks the world, tide and memory hashes for every reference and the random state where recorded. This check takes no frame timings and needs no Unreal installation.

The v9.7 tag adds [measurements and reproduction instructions](Performance97.md) for the verified v9.6 Windows build. The game, package and save schema are unchanged. Run `node Tests/Performance97/Check.cjs` to check the archived results without Unreal. Run fresh benchmarks in isolation using a separate output folder.

## 9.6 verification

Run `./Tests/Continuity9/Run.ps1 -Phase Timeline` to check location histories and repair attribution. Use `./Tests/Continuity9/VerifyHistory.ps1 -Windows Saved/Package/Windows` for the packaged view. The [continuity study](Continuity9.md) explains how to check attributions against the independent census.

## 9.5 verification

Run `./Tests/Transmission/Run.ps1 -Smoke -Check` to compare the archived paths with native decisions. The [light and teaching study](Transmission.md) describes the full run. Use the packaged Learn checks in both ecologies to verify the three recorded decisions, the hidden pulse and the return to the previous diagram.

## 9.4 verification

Run `./Tests/Cognition/Run.ps1 -Phase Siblings` for the family comparison fixtures. Run `./Scripts/VerifySiblings.ps1` against the Windows package for observer navigation, rewind, founder and newborn cases, missing records and three text sizes. The [inheritance study](Cognition.md) explains how to reproduce the experiments on native copies.

## 9.3 verification

Run `./Scripts/VerifyDisplay.ps1` against the packaged game. The [display check](Display.md) uses an isolated profile for preview, rollback and persistence across sessions. For the [forecast tests](Forecasts.md), use `./Tests/Forecasts/Run.ps1 -Phase Score -Smoke -Check` and repeat with `Steer` and `Ecology`.

## 9.2 verification

Run `./Tests/Landmarks/Run.ps1 -Study Places` to check the map reader, then `./Scripts/VerifyPlaces.ps1` after packaging. The offscreen check covers both rule sets and all three kinds of place. It checks the tick before Perry’s return, the return itself and a later empty interval. The view must preserve the cursor and leave the save directory untouched. See [The Way Back](Landmarks.md) for the matched navigation experiments.

## 9.1 verification

Run `./Tests/FamiliarFaces.ps1` for the bounded encounter replay, including a one-sided return, simultaneous transfers and extinction. Run `./Tests/Adaptation/Run.ps1 -Smoke -Check` for the controlled switches and one development sea. See the [adaptation study](Adaptation.md) for the full comparison.

## 9.0 verification

The combined Windows release passed the six interactive lessons in both ordinary and Second Nature seas. The packaged checks at 1920 × 1080 captured 22 views per mode. Opening a diagram held the world, tide, memory and replay position steady. In a Second Nature sea the inspector offered both F10 and F12, and the diagram intercepted F10 while open.

The primary build, stage and archive had identical Shipping executable hashes. The staged launcher passed the ordinary opening. The archived game passed both openings, 14 social views, two save restores, 23 explorer views and 149 gameplay captures. The final mixer check verified all 29 sound assets, mute, pause, replays, both crossings and the return to live play.

The Windows builds include the updated 8.3.1 captions. After integrating the launcher checks we repeated both sets of 32 opening views through the staged executable at 1280 × 720. Each retained the same decision, handoff and skip results as direct launch. The optional Second Nature rules leave historical seas available. At tick 9,600 the following checksums distinguish two versions of Sea 709.

| Rules | World | Tide | Social |
| --- | ---: | ---: | ---: |
| Ordinary wild | 3312381551 | 3506400662 | 0 |
| Second Nature | 2582052840 | 2560111041 | 1353585997 |

The memory checks covered 14 views each at 1280 × 720, 1920 × 1080, 2560 × 1440 and 3440 × 1440. They exercise actual controls at all three text sizes. Loading saves from both the live sea and an earlier view reproduced the same subsequent state. At tick 1,726 Otis had lost 8.47 energy to Bela. The second loss was visible at 1,744. Sea 71009 lost its last animal at tick 6,273 and received new founders at 6,321. No former neighbour carried over.

In the updated opening, Brin made decision 36 at tick 214 with Juno #28 nearest in Second Nature. At the end of the opening, watching to the end, skipping in orbit and skipping during a paused decision all reached tick 277 with world and tide hashes `1761443520` and `810532983`. The ordinary opening kept the 8.3 hashes. All nine 4K gallery scenes matched the [8.0 reference](Data/8.0/Gallery.csv). The Family checks passed for all 23 views.

The full set of 149 earlier gameplay images and the [202.197-second mixer check](Data/9.0/Mix.csv) ran on the 9.0 package before the final caption update. The mixer peaked at −11.45 dBFS. All 29 sound assets passed. After the wording changed we repeated both opening checks, Family, the social views at all four resolutions and the 4K gallery.

The native test suite passed, including the original lesson, empty eras, family records and mixed encounters. All 64 ordinary survey rows and all 32,768 archived rows from the 8,192 controller exercises matched. For the additional learning experiment and full ecological comparison, see [Recognition](Recognition.md) and [the field report](Data/9.0/Field/README.md).

The [native timings](Data/9.0/Field/Timing.csv) use eight passes per condition, alternating order. Median time per tick in busy Sea 70037 went from 67.59 to 69.41 microseconds. In Sea 71003 it went from 37.88 to 39.21 microseconds. Occupancy can dominate total time. In Sea 70057 the ordinary population ranged from 5 to 8 and the social population from 48 to 58. A full native context now occupies 2,830,716 bytes.

### Frame times

The [isolated comparison](Data/9.0/Timing.csv) covers 16 offscreen Shipping runs at 1920 × 1080 with automatic quality and sound disabled. These measurements preceded integration of the lesson interface. The combined native build reproduced all 16 end states. Each run starts at tick 9,600, warms up for 90 frames and measures 720 intervals. The quiet and busy seeds were selected for comparable populations in the archived data. The animals and camera can still follow different paths. The control is 8.3 at 1×, 3× and 10×, and ordinary 9.0 at ¼×. The table gives the 95th percentile in milliseconds. Lower values mean faster frames.

| Speed | Sea 91932 ordinary | Second Nature | Change | Sea 91638 ordinary | Second Nature | Change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| ¼× | 13.55 | 15.20 | +12.2% | 20.73 | 23.95 | +15.5% |
| 1× | 13.40 | 13.49 | +0.7% | 29.06 | 26.12 | −10.1% |
| 3× | 13.79 | 15.87 | +15.1% | 20.15 | 21.76 | +8.0% |
| 10× | 12.09 | 12.93 | +6.9% | 19.55 | 20.39 | +4.3% |

Three of eight comparisons exceeded the 10% target. A single pair per cell gives a performance check on this machine. It cannot separate memory overhead from population, camera or hardware variation. Both social runs at 10× averaged over 60 frames per second (100.32 and 63.39). At the fixed 60 Hz benchmark step, 10× requires 160 simulation ticks per second. All 16 final states matched independent native runs, including the memory checksum and tick 11,760 at 10×.

We waited for the other builds and renderers to finish before this comparison. The `otherJobs` column counts one-second samples with another compiler or renderer active. All 16 were clear. The [initial pass](Data/9.0/TimingShared.csv) overlapped other work and did not sample competing jobs. A [second pass](Data/9.0/TimingRepeat.csv) recorded overlap and was stopped after ten runs. We kept both sets separate from the table. All 26 earlier results agree with their isolated counterparts on simulation state and detail level.

## 8.3.1 verification

The primary build, staged copy and archived package produced identical Shipping executables. The staged launcher and the packaged executable each passed all 32 opening checks in Sea 709. The repository shortcut passed in Sea 70020. The Explorer test passed all 23 views. Starting the bare executable in the source checkout’s `Binaries/Win64` directory exited without producing the opening record. Use the root shortcut or a complete Windows package to play.

## 8.3 verification

The Windows build passed the opening tests at four resolutions, with 32 views captured per run. Seas 709 (1920 × 1080 and 3840 × 2160), 70020 (1280 × 720) and 71044 (2560 × 1080) all showed the five lines before the dive. The plunge remained clear of text. Watching to the end, pressing Enter in orbit and pressing Escape during a paused decision produced identical world and tide hashes within each sea at ticks 277 and 301.

In Sea 709, Brin made decision 36 at tick 214. At the end of the opening, Brin had made 46 decisions and the hashes were `15181611` and `2013595611`. The nine 4K gallery scenes matched the [reference camera and simulation records](Data/8.0/Gallery.csv).

The [game audio capture](Data/8.3/FirstLight.csv) lasted 201.408 seconds and peaked at −11.45 dBFS. The test isolated the low water sounds in orbit on a second playthrough. With only music enabled, the samples before the descent, while inspecting a decision, in the gap before live music and after an early skip all peaked below −90 dBFS.

## 8.2 verification

The Windows Shipping game produced two stereo captures at 48 kHz. The [storm run](Data/8.2/Storm.csv) at 1920 × 1080 lasted 117.76 seconds and peaked at −11.38 dBFS. The [clear-weather run](Data/8.2/Calm.csv) at 1280 × 720 lasted 120.75 seconds and peaked at −11.41 dBFS. Durations include the time needed to start each film and reconstruct recorded seas. The windows are relative to the individual recording. Use `-Calm` on VerifyAudio to repeat the second mix.

All 29 waves matched their expected channel counts, loop settings and durations. Each of the five live selections produced a signal after the previous fade. The music-only pause, master mute, zero-level mix and three held seeks measured digital silence in their checked intervals. Mara, Tara and Eos were audible at their recorded ticks. Their isolated sample peaks were −19.45, −18.38 and −17.93 dBFS respectively in the storm test. Each also survived a mono fold. These are measurements of the game output. Actual speakers, room acoustics and listening preferences vary.

The new sound bank regenerated byte for byte, as did the four new historical performances. A repeat import preserved all 29 SoundWaves. The native selector made 1,078 choices across 64 half-hour runs. The existing 64 wild survey rows matched the archive. The core, pursuit, lesson and life-record tests passed.

At 1920 × 1080 the packaged game passed the previous 143 gameplay captures and 23 explorer views. A separate 3840 × 2160 gallery matched the nine archived 8.0 subjects, camera records and checksums. The unattended observer additionally opened the mix from Help, changed the three levels, muted, reset and returned to the same world. Both the listener and the explorer returned Sea 709's world hash `3312381551` and tide hash `3506400662` at tick 9,600. The two pursuits returned Sea 71044's hashes `3294524006` and `2207751145` at tick 40,789.

### Live sound and frame time

The [18 runs](Data/8.2/Timing.csv) compare the same Shipping executable with the mixer active and hardware playback muted (`-MuteAudio`) or audio disabled (`-NoSound`). Each used the live Sea 709 camera, the automatic profile and a 1920 × 1080 window. For each condition run the three speeds in order with `Verify6.ps1 -Wild -Bench`. Add `-Audio` for the mixer. Use new tags for each run. The mixer ran first in pairs 1 and 3 and second in pair 2.

Each pass warmed up for 90 frames, then recorded 720 intervals. The table gives medians of three summaries. The range is across the three mean frame rates. The final column counts intervals across 2,160 frames. At every speed the paired runs agreed on tick, population range, rendering scale and both simulation checksums.

| Speed | Mixer | Mean fps | Range | p50 ms | p95 ms | p99 ms | Over 33.333 ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1× | Off | 60.92 | 60.10–64.01 | 15.87 | 24.79 | 28.84 | 6 |
| 1× | On | 63.54 | 60.72–66.17 | 15.13 | 23.21 | 27.90 | 2 |
| 3× | Off | 72.24 | 71.06–74.24 | 13.47 | 20.65 | 22.80 | 0 |
| 3× | On | 68.01 | 67.48–74.81 | 13.88 | 21.90 | 24.63 | 0 |
| 10× | Off | 85.76 | 83.48–92.52 | 10.78 | 17.75 | 20.51 | 0 |
| 10× | On | 85.89 | 83.94–92.99 | 10.53 | 18.71 | 21.25 | 0 |

The largest drop in median mean frame rate was at 3×, where p95 rose 1.25 ms with sound. At 10× p95 rose 0.96 ms. At 1× p95 fell 1.58 ms. The ranges overlap at every speed. These short whole-frame measurements include rendering waits and machine variation, so they cannot isolate the cost of the audio thread.

## 8.1 verification

The 1920 × 1080 Shipping run produced 166 checked images. The 143 earlier views matched the 8.0 capture list, including the clean photograph. The nine native 4K gallery views also matched the [8.0 reference](Data/8.0/Gallery.csv) on subject, time, camera and both simulation checksums.

The packaged explorer passed 23 views apiece at 1280 × 720, 1920 × 1080, 2560 × 1440 and 3440 × 1440. The proof uses the Slate hit grid to click the actual controls. It types a search containing gameplay keys, filters by Armour and Veil, follows Penn, returns from a clip, checks the enlarged layouts and backs out to a hidden HUD. The world and ecology checksums remain `3312381551` and `3506400662` at tick 9,600 in Sea 709.

| World | Tick | Check |
| --- | ---: | --- |
| Wild 709 | 9,600 | 121 lives, 38 alive, 5 surviving founder lines. One birth and one death at tick 4,549 leave the count at 15. |
| Wild 70020 | 11,520 | Nobody alive from 7,882 through 7,929. The next 30 founders appear at 7,930 regardless of their age. |
| Wild 71044 | 40,789 | Both Taras remain searchable. The pursuit log opens on #539 and returns to the selected encounter. |
| Classic 306 | 11,520 | Hal #48 descends from Ada #28 and died at tick 6,178. The card uses classic traits. |

The seven-day native observer run for seed 72001 reached 9,676,800 ticks and 145,203 lives. At the end, 44 were alive and the two checksums were `3244984091` and `40668061`. This checks the forward record. Packaged save and restore tests used shorter histories, including a save from the past.

### Menu timing

The [packaged timing sample](Data/8.1/Menu.csv) used 150,000 synthetic lives at 1920 × 1080. The rows themselves occupy 12.59 MiB at 88 bytes each. This excludes allocator overhead, indexes, controls and other engine memory. The first opening took 27.85 ms. The table gives the 95th percentile of 20 further samples per operation. Each measurement ends when Slate finishes drawing the controls on the CPU.

| Open the family view | Apply filters | Change results page | Build the population view |
| ---: | ---: | ---: | ---: |
| 11.49 ms | 10.81 ms | 9.55 ms | 11.04 ms |

### Live play

The [18 timed runs](Data/8.1/Timing.csv) compare the two Windows Shipping builds in Sea 709 at 1920 × 1080 with the explorer closed. Each row shows the median of three runs, the range of their mean frame rates and the total number of frames exceeding 33.333 ms across all 2,160 intervals. The earlier build ran first in pairs 1 and 3, second in pair 2.

| Speed | Build | Mean fps | Range of means | p50 ms | p95 ms | p99 ms | Slow frames |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1× | 8.0 | 69.18 | 60.59–69.45 | 14.05 | 21.34 | 25.89 | 6 |
| 1× | 8.1 | 68.55 | 67.94–68.89 | 14.21 | 21.23 | 26.01 | 0 |
| 3× | 8.0 | 76.15 | 73.44–78.12 | 12.50 | 20.29 | 22.65 | 0 |
| 3× | 8.1 | 74.14 | 74.09–78.10 | 12.73 | 20.19 | 21.97 | 0 |
| 10× | 8.0 | 94.64 | 89.96–95.53 | 9.54 | 16.85 | 19.77 | 0 |
| 10× | 8.1 | 92.56 | 90.43–95.42 | 9.92 | 17.02 | 20.07 | 0 |

At 1×, 3× and 10× the change in median p95 frame time was -0.52%, -0.49% and +1.01%, respectively. Lower frame times are better. Within each speed the two versions matched on final tick, population range, detail tier, render scale and both checksums. These timings describe one machine and scene.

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

The C core and neural controller are under LumenCore/Core. The classic World byte layout is unchanged. Rebuild native clients against Source/ThirdParty/Lumen/LumenCore.h. LLActor and LLPicture grew in 7.0, and ll_size() now includes the separate ecology and encounter history. LumeInquiry.h and LumenCore/Inquiry.inc expose a separate versioned observation interface. LessonMemory.cpp checks the two paths and manages bookmarks. LessonControls.cpp and LessonSheet.inl drive the replay. SiteMemory keeps the first shared shelter independently of the five-minute timeline. Resume reconstructs a checked .lumen snapshot under the matching rules for up to seven simulated days. Longer histories are archival only.

FirstTide handles the planet, descent, discovery captions and the lens handoff. The orbit and the bioluminescent water column use M_Orbit and M_Current8. M_Stratus8 forms the cloud banks. The older M_Deep material remains available for comparison. TideType.h draws the engraved wordmark from the 3.0 contours. LumeClock drives simulation and replay. LumenCore/History.inc mirrors the observation data at each tick alongside every checkpoint. LivingJournal.cpp chooses brief notices from that record. Landfall handles the camera, controls and capture. LumeShoal batches animated meshes. LumeHabitat builds the landscape, sea, lighting and sky. LumeHUD renders the observer controls. All geometry uses the simulation’s coordinate space. The shoreline material reads signed water depth from the displaced mesh. Clocks, camera motion, plant geometry and particle lighting never consume the simulation random stream.

See Tools/Audio/README.md, Weave.md and FirstTide.md for the public-domain editions, existing performances, cue timing and effects. Unreal Engine and its build tools are separate from this project archive.

## GitHub Actions on main

[Windows build](../.github/workflows/main.yml) runs on pushes to main only. The hosted Windows job checks script and project syntax, builds the native library and runs the core, replay, probe, wild, hunt, study, research figure and audio checks. To repeat the syntax checks locally, run `./Scripts/Lint.ps1` with PowerShell 7, Python 3 and Node.js on PATH. The other commands are in the workflow. Long studies and performance benchmarks stay manual.

Use Node.js 24.24.0 on Windows x64 for the byte-for-byte [score check](../Tools/Audio/Score.md). The hosted job pins this version because numerical differences between runtimes can change individual audio samples.

### Enable Windows Shipping

1. Prepare a dedicated, isolated Windows x64 runner with a short work path, Git, PowerShell 7, Node.js, Unreal 5.8 in the default location and the C++ tools above. Install the .NET Framework SDK (4.6 or newer) for the Unreal SwarmInterface module. If using a separate Unreal AutoSDK kit, set `UE_SDKS_ROOT` in the runner environment to the directory containing `HostWin64` before starting the runner. Run it in a session with a working GPU and audio device for the packaged checks. Use a disposable machine without personal credentials, access to private networks or unrelated files. A workflow can execute code on the runner. Review [GitHub’s runner security guidance](https://docs.github.com/en/actions/reference/security/secure-use#hardening-for-self-hosted-runners) before connecting it, especially for a public repository.
2. In **Settings → Actions → Runners**, register the runner with its default labels plus `lumen-ue58`. Keep the runner updated. In **Settings → Secrets and variables → Actions → Variables**, set the repository variable `LUMEN_SHIPPING` to `true`. Leave it unset to run only the hosted checks. An enabled job will queue if the runner is offline.
3. After the checks pass, the runner compiles the editor, checks lessons in both modes, packages Win64 Shipping and verifies both openings, social memory, the explorer, lighting, simulation and mixer. Download the ZIP from the successful run’s **Artifacts** section within one day. Extract the whole archive before launching `Lumenlife.exe`. People with repository read access can download it. Check the account’s artifact storage budget before enabling uploads.

The workflow has read-only repository access. It creates no tags or GitHub Releases. Keep any verified release archive separately before the artifact expires.
