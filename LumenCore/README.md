# LumenCore

Lumenlife is the game. LumenCore runs the simulation. Unreal presents the world.

To run the engine without Unreal, follow the [Windows prerequisites](../Notes/Build.md#build-on-windows) and run `./Scripts/BuildCore.ps1 -Test -CheckEndpoints` at the repository root. The checks start seas from fixed seeds and replay recorded encounters.

## Follow one decision

1. [LumenCore.c](LumenCore.c) builds the engine as one C11 translation unit. It selects a caller-owned context before entering the simulation. The internal headers share that context.
2. [The world tick](Core/engine.c) prepares the sea and advances the creatures. [The learner](Core/brain.h) reads a local scene and samples motor outputs. At 16 ticks per second, a decision every six ticks spans 375 ms.
3. [History.inc](History.inc) records the evidence used by replay. [Inquiry.inc](Inquiry.inc) lets experiments inspect a decision. A history record alone cannot resume a sea.

Unreal links `LumenCore.lib` and calls the [public C interface](../Source/ThirdParty/Lumen/LumenCore.h). Start with [LumeClock.cpp](../Source/Lumenlife/LumeClock.cpp) for stepping, rewind and return to live play. The [lab](../Tests/Lab.h) builds variants of the same code for controlled experiments.

Before editing, check [which studies instrument each phase](../Notes/Refactor.md#source-sensitive-studies-at-129), then run the [C checks](../Notes/CChecks.md) and [byte comparison](../Tests/Parity/README.md).
