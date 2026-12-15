# The Unreal game

This module connects the simulation to the camera, sea, creatures and interface. Start with `ALumeStage::Tick` in [Landfall.cpp](Landfall.cpp) to see how a frame handles input. Follow `Advance` to the simulation clock.

In [LumeClock.cpp](LumeClock.cpp), `Seek` selects the requested time and `RenderPicture` reads the native world into a display frame. [LumeHUD.cpp](LumeHUD.cpp) uses the frame and its history to show the selected Lume, journal and available controls.

From the repository root, run `./Scripts/Build.ps1 -Phase Compile` to build the native library and editor target. See [Build on Windows](../../Notes/Build.md#build-on-windows).
