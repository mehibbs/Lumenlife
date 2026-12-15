# The Unreal game

During live play, [Landfall.cpp](Landfall.cpp) attaches to the same standalone engine as the dashboard. [DeepVisit.cpp](DeepVisit.cpp) reads observations and sends commands. [EngineObservation.h](EngineObservation.h) updates the renderer and life records. The clock in Unreal projects received state. The standalone engine is the only writer.

The local clock's stepping and replay paths remain available to isolated diagnostics. [LumeHUD.cpp](LumeHUD.cpp) displays the selected Lume, journal and controls.

From the repository root, run `./Scripts/Build.ps1 -Phase Compile` to build the native library and editor target. See [Build on Windows](../../Notes/Build.md#build-on-windows).
