# The native interface

The Unreal module uses these C declarations to work with a LumenCore world. Start in [LumenCore.h](LumenCore.h). Allocate `ll_size()` bytes, initialise the world with `ll_init`, advance it with `ll_step` and read a picture with `ll_view`.

For a working example, follow the two copies of a world in [Check.c](../../../Tests/Check.c).

Run `./Scripts/BuildCore.ps1 -Test` from the repository root to build and test the library. [BuildCore.ps1](../../../Scripts/BuildCore.ps1) writes the generated `LumenCore.lib` beside these headers. [The Unreal build rules](../../Lumenlife/Lumenlife.Build.cs) link it into the game.
