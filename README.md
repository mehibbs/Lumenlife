# Lumenlife

Follow a swimmer from its first meal to its last day. In Lumenlife, each creature learns as it goes. You can pause the sea, revisit a meeting and watch what the next generation inherits.

[How do I play?](#how-do-i-play) · [How does it work?](#how-does-it-work) · [How do I build or contribute?](#how-do-i-build-or-contribute)

![A six-legged Lume walks out of the water onto the wet shore as lightning strikes across the bay.](Notes/Images/Lumenlife-8-Rain.png)

## How do I play?

**Lumenlife 13.6 · Lucky Thirteen** runs on Windows x64. Open **Lumenlife.exe** in the complete Windows package. Keep its folders together. If you have a source checkout, [build the game](#how-do-i-build-or-contribute) first.

1. **Pick a swimmer.** Let the opening finish in the default Wild sea. Click a Lume or press **Tab** to select one. Press **5** to follow it.
2. **Watch a meeting.** Look for a flash when two swimmers get close. Which one gained energy? If they swim past each other, follow one a little longer.
3. **Catch the turn.** Press **Enter**, then **J** for **Just now**. The sea pauses while you replay up to six seconds. Choose **Return to my view** to go back.

Press **0** to open the Field Guide and keep a page. Press **S** during play to save the sea. This release keeps world saves in `Worlds136`. The [player guide](Notes/Guide.md) covers recordings, cameras, experiments and [returning to a saved world](Notes/Guide.md#worlds-and-saves).

## How does it work?

**Why would a young Lume copy the swimmer that just took energy from her?** In a recorded sea, Hal feeds at Zora’s expense. Three ticks later she copies him. The encounter makes his movement available to imitate. The flash alone can’t tell you whether the lesson helped.

To find out, replay the moment twice. Both Zoras choose Hal. One keeps the changes to her network. The other skips just those changes. The same inputs and random draw produce slightly different turns, **+0.3245** with the lesson and **+0.3408** without it. Twelve seconds later the first Zora has eaten three meals and the second has eaten two.

By one minute, both have eaten six meals. A birth has changed which random numbers the two seas use. The experiment isolates the effect on the first turn. It leaves open whether imitation generally helps a population.

Open **Watch Zora.cmd** in the Windows package and press **X** to compare the paths. Or [trace the calculation](Notes/Research.md#one-turn-from-input-to-motion), [inspect the measured turns](Notes/Data/6.0/Decision.csv) and [follow both journeys](Notes/Data/6.0/Paths.csv).

## How do I build or contribute?

[LumenCore](LumenCore/README.md) runs the sea in C at 16 ticks per second. [Unreal](Source/Lumenlife/README.md) advances the clock and draws what you see. Both the game and the experiments use the same simulation.

**Run the simulation alone.** Install PowerShell 7, Node.js, Visual Studio 2022 with Desktop development with C++ and a Windows SDK. From the repository root, run the native checks and reproduce Zora’s encounter.

```powershell
./Scripts/BuildCore.ps1 -Test -CheckEndpoints
./Scripts/Intelligence.ps1 -Test Replay
```

Compare `Saved/Trials/Replay` with the [recorded results](Notes/Data/6.0/). Node.js alone can check the archived controller counts and charts with `node Scripts/ResearchFigures.cjs`.

**Build the game.** Add Unreal Engine 5.8 and its [Windows prerequisites](Notes/Build.md#build-on-windows). Use a short checkout path. The compile step builds the native library too.

```powershell
./Scripts/Build.ps1 -Phase Compile
./Scripts/Build.ps1 -Phase Run
```

See [packaging and launchers](Notes/Build.md#keep-the-primary-checkout-current) for a standalone build. Before changing the learner or tick order, read the [simulation checks](Notes/Refactor.md), [C tooling guide](Notes/CChecks.md) and [byte comparison](Tests/Parity/README.md).

### Find your way around

| I want to explore | Start here |
| --- | --- |
| How a Lume decides | [Engine](LumenCore/README.md) · [World and learner](LumenCore/Core/README.md) |
| How the game reads a sea | [C interface](Source/ThirdParty/Lumen/README.md) · [Unreal presentation](Source/Lumenlife/README.md) |
| Art and project settings | [Content](Content/README.md) · [Configuration](Config/README.md) |
| The sound of the sea | [Production tools](Tools/README.md) · [Audio sources and credits](Tools/Audio/README.md) |
| Building and testing | [Scripts](Scripts/README.md) · [Tests](Tests/README.md) |
| The evidence for a claim | [Notes](Notes/README.md) · [Study data](Notes/Data/README.md) |

[Experiment commands](Notes/Reproduction.md) · [Illustrated encounters and studies](Notes/Encounters.md) · [Release history](Notes/Releases.md) · [Earlier experiments](Notes/EarlierStudies.md)
