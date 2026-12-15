# Experiments and local builds

[Start here](../README.md) · [Complete instructions](Build.md) · [Native checks](Refactor.md)

## Build and run

### Run the experiments without Unreal

**With Node.js alone**, run `node Scripts/ResearchFigures.cjs` to check the archived controller counts and both research charts.

**To rerun the simulation** on Windows x64, install PowerShell 7, Visual Studio 2022 with Desktop development with C++ and a Windows SDK. From the repository root, choose a check.

```powershell
# Reproduce Zora’s two paths, including a control replay checked at every tick
./Scripts/Intelligence.ps1 -Test Replay

# Run the 8,192 isolated neural experiments
./Scripts/Intelligence.ps1 -Test Probe

# Build the C core and test the living world, replay and family history
./Scripts/BuildCore.ps1 -Test

# Check learning from familiar neighbours and run two paired wild seas
./Tests/Social/Recognition.ps1 -Smoke -Check
./Tests/Social/Run.ps1 -Smoke

# Check the wild pursuit study and the single-tick shade comparison
./Scripts/Hunt.ps1 -CheckOnly
./Scripts/Study.ps1 -CheckOnly

# Replay Tavi’s encounter and verify the eight recorded journeys
./Tests/Tools/Run.ps1 -At 71028,23838,51,172
./Tests/JourneyStudy/Run.ps1
```

The first two commands write CSVs under `Saved/Trials/Replay` and `Saved/Trials/Probe`. Compare them with the [archived results](Data/6.0).

Run `./Scripts/Wild.ps1 -Count 64` for the wild survey or `./Scripts/Study.ps1` for all seven shelter conditions. The latter compares all 343 rows with the archive. Add `-ReportOnly` to summarise the archived shelter data without compiling.

### Play in Unreal Engine

The Windows build uses Unreal Engine 5.8, MSVC 14.44 and Windows SDK 10.0.26100. Use a short checkout path. The compile step builds the native library automatically.

```powershell
./Scripts/Build.ps1 -Phase Compile
./Scripts/Build.ps1 -Phase Run -Width 1920 -Height 1080
```

For a Windows release, run `./Scripts/Build.ps1 -Phase Release` in the primary checkout. This rebuilds the project, checks the Shipping executables and tests the opening through the launcher. Double-click [Play Lumenlife.cmd](../Play%20Lumenlife.cmd) at the repository root to run the staged build. The complete Windows package is in `Saved/Package/Windows`.

For a development build in a separate worktree, run `-Phase Compile` followed by `-Phase Package`. See [build, test and capture instructions](Build.md) for custom engine paths, benchmarks and cinematic capture.

<details>
<summary>Follow a tick through the source</summary>

| Layer | Where to look |
| --- | --- |
| Life | [`engine.c`](../LumenCore/Core/engine.c) advances movement, feeding, social contact, births and deaths. |
| Social memory | [`social.h`](../LumenCore/Core/social.h) keeps the four local traces. [`LumeSocial.h`](../Source/ThirdParty/Lumen/LumeSocial.h) exposes the last decision and retained encounters to the observer. |
| Learning | [`brain.h`](../LumenCore/Core/brain.h) reads the local scene, updates the recurrent actor and critic and samples controls. [`palm.h`](../LumenCore/Core/palm.h) adds grip and adjusts movement. |
| Experiments | [`Inquiry.inc`](../LumenCore/Inquiry.inc) supports the paired lesson replay. [`Lab.h`](../Tests/Lab.h) selects alternative learning rules for the test programs. |
| Observation | [`History.inc`](../LumenCore/History.inc) records events alongside simulation checkpoints. [`LumenCore.h`](../Source/ThirdParty/Lumen/LumenCore.h) exposes the native interface. |
| Genealogy | [`LifeLedger.cpp`](../Source/Lumenlife/LifeLedger.cpp) remembers each entry and death. [`LifeQuery.cpp`](../Source/Lumenlife/LifeQuery.cpp) and [`PopulationSeries.h`](../Source/Lumenlife/PopulationSeries.h) calculate relatives and counts through the chosen tick. |
| Time | [`LumeClock.cpp`](../Source/Lumenlife/LumeClock.cpp) drives live time and replay. [`SiteMemory.cpp`](../Source/Lumenlife/SiteMemory.cpp) keeps the first shelter available beyond the ordinary five-minute window. |
| Sound | [`SeaSound.cpp`](../Source/Lumenlife/SeaSound.cpp) places the sounds of the animals and mixes the habitat. [`LumeScore.h`](../Source/Lumenlife/LumeScore.h) chooses the next piece and the rest between performances. |
| Opening | [FirstTide.cpp](../Source/Lumenlife/FirstTide.cpp) connects the orbital camera to the same swimmer you follow during play. [FirstMind.inl](../Source/Lumenlife/FirstMind.inl) reads one decision and shows a selection of its connections. |
| Presentation | [`Landfall.cpp`](../Source/Lumenlife/Landfall.cpp) controls the camera. [`LumeShoal.cpp`](../Source/Lumenlife/LumeShoal.cpp) draws the creatures. [`LumeHabitat.cpp`](../Source/Lumenlife/LumeHabitat.cpp) builds the coast. |

</details>
