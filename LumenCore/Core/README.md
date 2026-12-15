# Inside a simulation tick

LumenCore advances the sea 16 ticks per simulated second. To try it without Unreal, run `./Scripts/BuildCore.ps1 -Test` in PowerShell 7 from the repository root. See the [Windows setup](../../Notes/Build.md#build-on-windows) for the compiler and SDK.

Start at `ll_step` in [the C entry point](../LumenCore.c), then follow `step` in [engine.c](engine.c). The engine updates resources and builds the spatial grid before movement. Contacts use that grid but read each animal’s changing position and energy.

When a Lume is due to decide, `refresh_motors` calls `decide` in [brain.h](brain.h). Follow `respond` there to see how the previous reward affects the next action.
