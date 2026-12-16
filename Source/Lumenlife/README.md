# The Unreal game

During live play, [Landfall.cpp](Landfall.cpp) attaches to the same standalone engine as the dashboard. [DeepVisit.cpp](DeepVisit.cpp) reads observations and sends commands. [EngineObservation.h](EngineObservation.h) updates the renderer and life records. The clock in Unreal projects received state. The standalone engine is the only writer.

The local clock's stepping and replay paths remain available to isolated diagnostics. [LumeHUD.cpp](LumeHUD.cpp) displays the selected Lume, journal and controls.

[ExploreFlight.cpp](ExploreFlight.cpp) takes over from the last presented camera transform. Mouse movement rotates the lens in place. Translation uses elapsed display time, so the player can fly around a paused scene. The view stores the exact lens for inspection and a separate point on the terrain for place-based shots.

[LumeHabitat.cpp](LumeHabitat.cpp) places the submerged kelp and [shore vegetation](CoastDetail.inl) from the world seed. Kelp bends with observed time and fades as the sea opens. The same light direction drives the sun and its reflection. These plants and stones are scenery. The fronds that Lumes can actually move come from the engine and are drawn by [LumeWorks.cpp](LumeWorks.cpp).

From the repository root, run `./Scripts/Build.ps1 -Phase Compile` to build the native library and editor target. See [Build on Windows](../../Notes/Build.md#build-on-windows) and [Check Explore graphics](../../Notes/Build.md#check-explore-graphics).
