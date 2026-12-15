# Lumenlife

**Lumenlife is an artificial life simulation you can explore in 3D.** A Wild sea begins with 30 luminous creatures called Lumes, each with its own neural network. Follow one from open water onto land, pause to see how it chose a direction, then speed through generations to see what its descendants inherit.

A Lume can drag a wet frond across the shore. Even after it dies, its offspring can walk in the shade it left behind. **Can a population learn to build shelters without a reward for building?**

In [two field studies](#research) we ran **2,156 world simulations** spanning **1,600 simulated hours** and **1,167,181 births**.

[How do I play?](#how-do-i-play) · [How does it work?](#how-does-it-work) · [Research](#research) · [How do I build or contribute?](#how-do-i-build-or-contribute)

![A six-legged Lume walks out of the water onto the wet shore as lightning strikes across the bay.](Notes/Images/Lumenlife-8-Rain.png)

## How do I play?

**Lumenlife 13.9 · Lucky Thirteen** runs on Windows x64. Open **Lumenlife.exe** in the complete Windows package. Keep its folders together. If you have a source checkout, [build the game](#how-do-i-build-or-contribute) first.

1. **Pick a swimmer.** Let the opening finish in the default Wild sea. Click a Lume or press **Tab** to select one. Press **5** to follow it.
2. **Watch a meeting.** Look for a flash when two swimmers get close. Which one gained energy? If they swim past each other, follow one a little longer.
3. **Catch the turn.** Press **Enter**, then **J** for **Just now**. The sea pauses while you replay up to six seconds. Choose **Return to my view** to go back.

Press **0** to open the Field Guide and keep a page. Press **S** during play to save the sea. This release keeps world saves in `Worlds139`. The [player guide](Notes/Guide.md) covers recordings, cameras, experiments and [returning to a saved world](Notes/Guide.md#worlds-and-saves).

## How does it work?

[**LumenCore**](LumenCore/README.md) simulates the world in C at **16 ticks per simulated second**. It controls the tide and food supply, moves the animals and runs their neural networks.

[**Unreal Engine 5**](Source/Lumenlife/README.md) advances the clock and reads the world through a [C interface](Source/ThirdParty/Lumen/README.md). It renders the sea, animates the Lumes and lets you inspect the signals inside a brain. The camera never draws on the simulation’s random numbers.

The same C code runs our experiments without rendering a single frame. Given the same starting seed and rules, we can reproduce a decision you saw on screen. Then we can copy the world, switch off learning in one copy and follow both populations for generations.

### Inside the neural network

Every six ticks (**375 milliseconds** of simulated time), a Lume makes a decision. Its [recurrent neural network](LumenCore/Core/brain.h) combines **32 inputs** with **10 memory cells**. The inputs include the direction of food, a neighbour’s motion, light signals and the Lume’s own energy. Each cell carries some of its previous activity forward, so the same view can provoke a different response on the way back.

The **actor** uses those inputs and the updated memory to control turning, thrust, energy exchange and light. Random variation lets the Lume explore different actions. The **critic** uses the same information to predict future reward. A separate [hand controller](LumenCore/Core/palm.h) adjusts grip, steering and speed around fronds.

![A Wild Lume has 420 recurrent weights, 168 actor weights, 42 critic weights and 66 hand weights. Both the motor outputs and the reward forecast use the updated memory.](Notes/Images/controller.svg)

The Wild controller has **696 adjustable weights**. Each weight determines how strongly one signal pushes a calculation up or down. In [Second Nature](Notes/Recognition.md), four extra inputs tell the actor and critic about past encounters with the nearest visible neighbour. That brings the total to **716 weights**.

### Actor–critic reinforcement learning

A Lume spends energy swimming towards food. The meal might come several decisions later. **How does the network learn which turn helped?**

Food adds to the reward signal. Movement and signalling subtract from it. At the next decision, the critic compares its previous forecast with the reward received plus a discounted estimate of future reward. The difference is the **temporal-difference error**. Even a meal can produce a negative error if the critic expected more.

![The actor samples a movement. Energy gains and costs feed into the critic’s prediction error, which updates the network before the next action.](Notes/Images/learning.svg)

Each weight has an **eligibility trace**, a fading record of its role in recent decisions. A motor trace retains 84% of its previous value at each step. Four decisions later, about half of the original contribution remains. The prediction error acts on these traces, so a delayed meal can still reinforce the turn that led to it.

Press **F12**, then **4** to [delay a meal in the interactive diagram](Notes/Learn.md). Use **Space** to apply or undo the delay. The [research notes](Notes/Research.md#how-a-decision-changes-the-network) walk through the calculation.

### What survives a generation?

Young Lumes can imitate the movements of an adult that has just gained energy. They also inherit part of what their parent learned. At birth, the simulation takes the parent’s initial weights, adds a fraction of its lifetime changes and introduces mutations. Memory, the critic and learning traces start fresh. We can [vary that inheritance rule](Notes/Cognition.md) to study how learning interacts with natural selection.

Lumes also inherit a changed shoreline. Shade lowers the energy cost of walking. A Lume that moves a frond gets no bonus for building, yet another can benefit from its work. In the [shelter experiments](Notes/Study5.md), Lumes made useful placements in all 48 worlds, even when we froze the hand controller’s weights. Whether they learn to become better builders remains open.

## Research

We started **1,078 pairs of worlds** with matching animals and terrain. In each pair we changed one rule and let the populations diverge.

| Field study | What changed? | Simulations | Simulated hours | Births |
| --- | --- | ---: | ---: | ---: |
| [The Long Watch](Notes/LongWatch.md#what-changed-in-the-sea) | Could neural weights change during a lifetime? | 108 | 576 | 475,424 |
| [Second Nature](Notes/Data/9.0/Field/README.md#independent-ecological-check) | Could the network use four additional social memory inputs? | 2,048 | 1,024 | 691,757 |

The Long Watch ran 48 pairs for [three hours](Notes/Data/7.1/Survey/Field.csv) and six pairs for [a full day](Notes/Data/7.1/Day/Field.csv). One population reached **generation 758**. The [1,024 half-hour pairs](Notes/Data/9.0/Field/Confirmation/Field.csv) in Second Nature recorded **329,552,514 individual decisions**. These totals count each world once, at its final checkpoint.

### Can a neural network learn from a delayed reward?

In a separate [controlled test](Notes/Research.md#can-we-show-learning-on-a-controlled-task), the network had to learn which way to turn in response to a cue. With two unrelated decisions before feedback arrived, it chose correctly **68.82%** of the time in the second half of the test. With weights held fixed, it scored **50.00%**.

Could the network learn from even later rewards? We increased the fraction that motor and recurrent traces retain at each decision from **84% to 94%**.

![The longer trace raised accuracy from 54.0% to 57.5% with eight intervening decisions, but lowered it from 68.8% to 65.6% with two.](Notes/Images/credit.svg)

The longer trace improved accuracy at a delay of eight decisions but reduced it at two. In a [follow-up with whole populations](Notes/Research.md#which-changes-earned-a-place-in-the-game), the longer trace led to fewer births. We kept the original learner.

### Does learning make an adult a better hunter?

We [replayed 50,342 scenes](Notes/LongWatch.md#did-the-same-adult-improve) twice, keeping each adult’s memory and surroundings intact. In one copy we restored its birth weights. We then froze learning in both copies and watched for six seconds.

In [791 scenes](Notes/Data/7.1/Survey/Forks.csv), changing the weights changed whether the adult gained energy in a pursuit. **397** favoured the current weights and **394** favoured the birth weights. That leaves a net difference of just three successes, too little to establish a hunting advantage.

## How do I build or contribute?

**Run the simulation alone.** Install PowerShell 7, Node.js, Visual Studio 2022 with Desktop development with C++ and a Windows SDK. From the repository root, run the native checks and [8,192 controller experiments](Notes/Research.md#counting-experiments) covering memory, delayed rewards and changing rules.

```powershell
./Scripts/BuildCore.ps1 -Test -CheckEndpoints
./Scripts/Intelligence.ps1 -Test Probe
```

Compare `Saved/Trials/Probe/Probe.csv` with the [archived results](Notes/Data/6.0/Probe.csv). Node.js alone can check the **2,031,616 scheduled decisions** and charts with `node Scripts/ResearchFigures.cjs`.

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

[Experiment commands](Notes/Reproduction.md) · [Illustrated encounters and studies](Notes/Encounters.md) · [Release history through 13.9.1](Notes/Releases.md) · [Earlier experiments](Notes/EarlierStudies.md)
