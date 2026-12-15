# Unreal project defaults

To trace startup, open [DefaultEngine.ini](DefaultEngine.ini). The game opens Unreal’s Entry map and selects `LandfallMode`. In [Landfall.cpp](../Source/Lumenlife/Landfall.cpp), the mode sets the controller and HUD classes. The local controller then spawns the stage.

[DefaultGame.ini](DefaultGame.ini) sets the project title and tells the packager to cook the Entry map and the assets under `/Game/Lumen`. Mouse capture and cursor locking are configured in `DefaultInput.ini`.

For a check that follows the opening from orbit into the sea, see [First Light](../Notes/Build.md#first-light).
