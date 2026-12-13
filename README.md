# Lumenlife

**What does a Lume remember about a familiar neighbour?**

Lumenlife is a playable artificial life experiment built in C and Unreal Engine. Each creature, called a Lume, has its own recurrent neural network. It learns from the energy it gains and spends, can copy its neighbours and passes some of what it learns to its offspring.

In the Second Nature version of Sea 709, Bela gives Otis energy and also takes some away. Otis can remember both. Watch what happens the next time those two meet. Each Lume learns how to use those experiences while you watch.

[Inside a Lume](#inside-a-lume) · [Research](#research) · [Implementation notes](Notes/Research.md) · [Watch a world](#watch-a-world) · [Build and run](#build-and-run) · [Release history](#release-history)

![Hal on the wet rock under a storm, with a translucent bell, fins and six legs.](Notes/Images/Lumenlife-8-Rain.png)

*Hal comes ashore in Opal Deep. A little over two and a half minutes later, a young Lume called Zora will copy him.*

## The First Neighbours

What happens after the last visitor leaves a shelter? Press **F7**, choose **Q** for shelters, select a visit and press **R**. Follow that spot through repairs, quiet intervals and the arrival of new visitors, even if the original fronds have gone.

[Follow a place through time and examine the evidence for settlement](Notes/Continuity9.md)

## A Light Between Us

Press **F12**, then **7**. Predict Esme’s next turn. Press **Space** to compare the recorded turn with a replay that hides one neighbour’s light. In one encounter the turn reverses. Does that help her find food?

[Explore the three decisions and the wider study](Notes/Transmission.md)

## The Cost of Thought

Open **Family** with **F5** and select **Siblings** on a life card. In ordinary Sea 709 at tick 9,600, three siblings have similar chances to imitate an eligible demonstration. One has copied seven lessons, one has copied three and the youngest has copied none. Compare their ages and decisions before drawing conclusions.

[See the family comparison and inheritance experiments](Notes/Cognition.md)

## A Moment Ahead

During play, press **Esc** to open [Settings](Notes/Display.md). Preview a resolution, then choose **Keep** to use it across worlds. If the new size is hard to read, wait 15 seconds and the previous size returns.

In the [forecast study](Notes/Forecasts.md), Bela’s last 13 similar situations all led to contact. Her next one didn’t. The research replay lets you compare each prediction with the outcome. The simpler proximity check performed better overall, so the simulation keeps its existing steering.

## The Way Back

Press **F7** while watching a wild sea to open **Places**. Pick a shelter, feeding place or crossing and follow one visitor’s route. The strip under the map shows when anyone was nearby. Rewind before a return and the map will stop at the earlier tick.

In Second Nature Sea 71028, Perry travelled 444.85 units between two uses of the same frond. [Trace Perry’s journey](Notes/Landmarks.md) and see how the experiment tested whether a Lume could remember a destination.

## Familiar Faces

Open **Meet Otis.cmd**, select Bela and press **H**. Otis went more than six seconds without seeing Bela as his nearest neighbour four times. Only twice did he see her again after the two swam more than 300 units apart. Press **R** to find neighbours he saw again after such a separation, or **V** to read Bela’s side of the encounter.

[Follow the pair through time](Notes/FamiliarFaces.md) · [How quickly can a Lume revise what it learned?](Notes/Adaptation.md)

## Second Nature

**Start Second Nature.cmd** opens a fresh sea with social memory. In the game press **Home**, then **B** to start one. Each sea keeps its rules when you save or restart it.

Open **Meet Otis.cmd** to visit Sea 709 at tick 1,744. Otis has received 3.13 energy from Bela, given 5.45 and lost 17.68 to Bela’s drains. Look at **Last decision** to see the contribution of memory to Otis’s four controls. Close the view with **F5** to follow the pair. Press **F10** in live play to see who the current Lume remembers.

![Otis’s memory of Bela, showing gifts, losses and the effect of recall on the last decision.](Notes/Images/Lumenlife-90-Otis.png)

The animals have room for five individual records. How often a neighbour was nearest, gifts received, losses to drains and food shared with that neighbour each leave a fading trace. A Lume can use them when it sees that individual again. Nothing rewards it for making friends or holding a grudge.

In a [controlled learning task](Notes/Recognition.md), two histories produced the same old affinity score. After practice the animals chose the rewarded turn 54.70% of the time with the new inputs and 50% with the old ones. They were slow to adjust when the rule reversed. Across 24 development seas, hiding these inputs for a single decision changed a turn sign or exchange category in 176 of 5,996 tested encounters. That experiment runs in the test suite. The memory view only reads the animal’s own record.

**Why a separate sea?** In [1,024 paired half-hour worlds](Notes/Data/9.0/Field/README.md), 872 ordinary seas and 848 with the new memory reached the first shared shelter by minute 12. The uncertainty still allows a drop larger than the five percentage points set before the test. By minute 30 both had reached 1,023. The original wild rules remain the default.

## One lesson, two paths

**Hal took energy from Zora. Three ticks later she copied him. Did that help her?**

We replayed tick 6,070 twice. Both Zoras sense the same neighbour, carry the same memory and draw the same random numbers. On one copy we skip just the changes to Zora’s weights from imitating Hal. Her own reinforcement learning continues.

The first difference is tiny. Her turn changes from **+0.3245** with the lesson to **+0.3408** without it. Twelve seconds later, one Zora has found **three meals** and the other **two**.

![Zora’s recorded routes and food intake. With the lesson she reaches 45 food energy in twelve seconds versus 30 without it. Both reach 90 by one minute.](Notes/Images/zora.svg)

A minute later both have eaten six meals. The Zora who copied Hal has **less energy left**. A birth on her path changed the timing of later random draws. We can trace the first turn to that lesson. The minute that follows includes everything else that changed in her world.

**Try it.** Open **Watch Zora.cmd** in the Windows build or launch with `-LumeLesson`. Press **X** to compare the paths, **3** for twelve seconds and **4** for a minute. **V** shows the 3D replay. Press **Z** in your own sea to investigate another lesson.

[Trace the turn through the code](Notes/Research.md#one-turn-from-input-to-motion) · [See the replay screen](Notes/Images/Lumenlife-6-Lesson.png) · [Read the native test](Tests/Replay.c) · [Inspect all 1,986 position samples](Notes/Data/6.0/Paths.csv)

## Inside a Lume

**Try it in the simulation.** Choose **Learn more…** or press **F12** while watching a Lume. Predict what happens if you silence one connection, then press **Space** to see the result. The [six interactive diagrams](Notes/Learn.md) also cover memory, reward, delayed credit, imitation and paired experiments. **Esc** returns to the same moment.

The first Lumes in a sea start with randomly initialised networks. Each makes a decision every **375 milliseconds** of simulated life, or six ticks at 16 Hz. The same C code runs in a headless experiment and under the Unreal Engine camera.

![Thirty-two inputs and ten memory values feed 420 recurrent weights. The actor and critic use 210 more. The hand policy shares the memory and adds 66.](Notes/Images/controller.svg)

The diagram shows the original 696 weights. Second Nature adds four inputs directly to each of the four motor outputs and the critic. That brings the total to **716 adjustable weights**. The new weights start at zero in founders.

1. **Sense.** A food light registers as strength and direction relative to the body. Turn around and those numbers change. Other inputs include energy, the nearest visible neighbour’s motion, a fading score from previous encounters and [light signals](Bridge/Core/signals.h).
2. **Remember.** Ten recurrent cells mix the current inputs with the previous state at different rates. Two animals looking at the same light can respond differently because of what happened on the way there.
3. **Act.** The [actor](Bridge/Core/brain.h) produces preferences for turn, pace, energy exchange and light. Exploration adds variation. Near a frond, a [second policy](Bridge/Core/palm.h) can grip it and adjust steering and pace.
4. **Learn.** The critic predicts future reward. Food, gifts, drains and the cost of moving and signalling all matter. At the next decision, the difference between the prediction and the updated estimate changes the weights behind earlier choices.

There’s no output for “hunt” or “build”. A Lume can pull wet fronds together. The shade may lower the cost of walking for someone who arrives later. The [shelter detector](Bridge/Core/materials.h) can tell the camera where to look, but it gives the animal no reward.

<details>
<summary>How reinforcement learning works, down to one update</summary>

Imagine a Lume trying a slightly different turn and slipping into shade. Walking now costs less than expected. Which of its recent decisions should change?

![A clockwise loop from sampling a movement through energy costs and gains to a prediction error that updates earlier decisions before the next action.](Notes/Images/learning.svg)

In [`respond()`](Bridge/Core/brain.h), the **temporal-difference error** compares the last forecast with the reward since then and a discounted estimate of what comes next.

```text
δ = clamp(reward / 11 + 0.96 × current_value − previous_forecast, −1.5, 1.5)
```

A fading **eligibility trace** records which weights contributed to recent decisions. The error acts on the previous traces before the next movement is sampled. The recurrent layer also passes credit back through up to four cached transitions. The [implementation notes](Notes/Research.md#how-a-decision-changes-the-network) walk through the order of operations, exploration noise and update limits.

</details>

### What survives a lifetime?

A juvenile can imitate a nearby adult’s recent movements using **its own** senses. Learning can also cross generations at birth. A child inherits its parent’s starting weights with mutations and a fraction of the changes the parent acquired during life. The model uses **52%** of the change in recurrent weights, **68%** for motor outputs and **60%** for the hand, with damping and limits. Each child starts with fresh memory, critic weights and learning traces.

That makes it possible for a population to change even when its individual members show little improvement. Body traits change too. In [wild seas](Notes/Tide.md), a stronger bite makes grazing less efficient and heavier armour slows the swimmer.

## Research

**Does experience help a Lume solve a problem it gets wrong at birth?** A better outcome could also come from luck, a useful body or a good starting position. We can freeze weight updates, restore one adult’s birth weights or remove a single lesson. Each experiment answers a different question.

### Which turn earned the reward?

Suppose a meal comes several turns after the choice that led to it. An eligibility trace gives older actions a fading share of the credit. We tried slowing that fade, from 84% of the trace retained at each decision to 94%. In **8,192 simulated controller experiments**, we tested memory, delayed rewards and changing rules. Each run used one controller in isolation. Together they cover **2,031,616 decisions**.

In one test a cue tells the animal which way to turn. Half the trials reverse what the cue means. With two unrelated decisions between the turn and its reward, a controller with frozen weights scored **50.0%**. The ordinary learner reached **68.8%**. It learned a rule from delayed feedback.

![The usual trace retains 84% per decision and the longer trace retains 94%. With two intervening decisions accuracy fell from 68.8% to 65.6%. With eight it rose from 54.0% to 57.5%.](Notes/Images/credit.svg)

The longer trace hurt accuracy at a delay of two decisions and helped at eight. Would it help in a living sea? Across **32 matched seeds**, the Lumes collected more food when the richest patch suddenly moved. In ordinary ten-minute runs they collected less food per second of life and had fewer offspring.

| Measure | Usual learner | Longer trace |
| --- | ---: | ---: |
| Food energy per starting Lume in the 48 seconds after a switch | 53.58 | 58.16 |
| Food energy per 100 seconds of Lume life in ordinary seas | 67.03 | 62.40 |
| Births per ordinary sea in ten minutes | 58.38 | 41.47 |

**We kept the original learner.** The switch gain of 8.55% fell short of the planned 10%, and the cost in ordinary seas mattered. The [protocol](Notes/TrialProtocol.md), [raw trials](Notes/Data/6.0/Probe.csv) and [paired intervals](Notes/Data/6.0/Intervals.csv) let you check that decision.

### Do Lumes learn to hunt?

Over **576 simulated hours**, we ran 54 pairs of seas with learning enabled or lifetime weight changes frozen. In the three-hour survey, the rate of successful pursuits per 1,000 seconds of Lume life was **13.4% higher with learning**. A success means the pursuer absorbed energy. In 59.2% of those successes the target took energy back on the very same tick.

We replayed **50,342 natural scenes** for six seconds each, twice. We kept the scene and the adult’s incoming memory intact. One copy used its current weights, the other its birth weights. Weight updates stopped in both.

| Did the adult complete a successful pursuit? | Paired scenes |
| --- | ---: |
| Only with current weights | 397 |
| Only with birth weights | 394 |
| With both sets | 197 |
| With neither | 49,354 |

The net difference was three successes in 50,342 scenes. We also ran **220,944 paired trials** on a moving course. In the three-hour survey, adults tested with their birth weights scored 16.49% early on and 22.87% towards the end. These were different animals. Selection, inheritance and body changes could all contribute. [The Long Watch](Notes/LongWatch.md) follows the population for more than 700 generations.

[Research notes and trial counts](Notes/Research.md) · [Natural scene data](Notes/Data/7.1/Survey/Forks.csv) · [Replay code](Tests/HuntFork.c) · [Repeat the experiment](Notes/LongWatch.md#repeat-the-experiment)

### What would convince us next?

Our longer-term question is whether a community can keep a skill after the Lume that discovered it has died.

- **Recognition.** Would a Lume spend more energy helping a familiar neighbour than a stranger in the same situation?
- **Anticipation.** Can it choose a route before food comes back into view, and change course when the food moves?
- **Culture.** Can a pupil pass on a useful technique after the first teacher dies? Would it still spread if the pupils were unrelated?
- **Settlement.** If the original builders disappear, will later generations return, repair the shelter and keep using it?

These are open questions. A shelter gives us a place to start.

## The shelter experiment

Vika finds shade under a frond that another creature moved. Later, she drags a second frond into the same structure, adjusts it and dies. **Three quarters of a second later the shelter helps her child, Alea.**

![Vika, a translucent Lume, dragging a veined frond across the shore in Civilisation.](Notes/Images/Lumenlife-5-Vika.png)

Did Vika’s movement make a measurable difference? We copied the whole world one tick before Alea’s visit qualified and changed which fronds cast shade. All moved shade together saved Alea **0.007973 energy** that tick. The observer credited **0.005104** to Vika’s frond alone.

The harder question is whether learning helps Lumes build. A shared shelter needs at least three connected pieces, two movers, two beneficiaries and evidence across generations. In 48 matched seas, **37** reached that milestone with adaptive hands and **35** with hand weights frozen. Six seas reached it only with adaptive hands and four only with frozen hands. The paired 95% interval for the difference spans −8.33 to +16.67 percentage points. Both groups kept learning through the rest of the network.

[Study design and all seven conditions](Notes/Study5.md) · [343 trial records](Notes/Data/Study5.csv) · [The encounter log](Notes/Data/5.0/Encounter.csv) · [Inspect Alea’s grip](Notes/Images/Lumenlife-5-Field-notes.png)

## Watch a world

**Lumenlife 9.6 · The First Neighbours** runs on Windows. Start **Lumenlife.exe** for a fresh wild sea, or [build from source](#build-and-run). You’re an observer. You can slow time, inspect a decision and follow a family without choosing where anyone goes.

![Brin swimming between sensory inputs and motor outputs, with ten memory cells lit around the bell.](Notes/Images/Lumenlife-83-Brin.png)

*Sea 709, 29.8 seconds into the opening. Brin has made 36 decisions. Press **Space** while the network is visible to see the prediction error behind the latest update. [Follow the lights](Notes/Guide.md#watch-a-decision).*

| In the Windows build | What to look for |
| --- | --- |
| **Start Second Nature.cmd** | Meet a new population from orbit with social memory active from birth. |
| **Meet Otis.cmd** | See what Otis remembers of Bela. **Esc** opens Family and **F5** returns to play. |
| **Meet Brin.cmd** | Descend from orbit into Sea 709. Watch Brin’s neural network at work, then press **I** during play to compare responses at birth and now. |
| **Watch Zora.cmd** | Watch one imitation update change a life. Press **X** to compare both paths. |
| **Explore the Tide.cmd** | Find Mara’s birth in Sea 709. A meal and a birth can share a tick. |
| **Watch Tara and Eos.cmd** | Press **F3**. Tara chases Eos, then 6.75 seconds later Eos chases Tara. Each takes energy at both contacts. |
| **Explore Willa.cmd** | Compare Willa’s armour with her three children. Follow Cyra’s line through the population. |
| **Listen to the sea.cmd** | Follow Brin underwater. **F9** opens the mix and **Enter** requests a different piece during live play. |
| **T** during play | Follow the classic Opal Deep opening from orbit. **D** restarts at the Civilisation film. Save first. |

![Willa between her parent Lyra and her children Suki, Lana and Penn in Sea 709.](Notes/Images/Lumenlife-81-Family.png)

*Sea 709 under the 8.x rules, ten minutes in. Five of the thirty founding lines still have living members. Cyra’s line accounts for 18 of the 38 survivors.*

<details>
<summary>Controls, photographs and saves</summary>

| Key | While observing |
| --- | --- |
| **F10** | Read social memory in a Second Nature sea. Press **M** on a Family card for the same view. |
| **F5** | Open the family tree and directory. Press **/** to search for a name or number. |
| **F6** | Inspect population changes, compare founder lines and choose a trait range. |
| **A** | Replay an encounter, compare inherited traits or see where a Lume got its energy. |
| **F4** | Open the pursuit log. Inside it, E cycles through the study and F4 switches to the atlas. |
| **F3** | Watch a short sequence of highlights from this world. |
| **F2** | Toggle captions for the followed animal. |
| **Home** | Browse saved worlds, start a Second Nature sea with **B**, or restart this seed. |
| **1 – 4** | Set speed from ¼× to 10×. Space pauses. |
| **N** | Begin another wild sea. |
| **I** | Compare the Lume’s inherited and current responses to the same sensations and memory. |
| **F** / **J** | Trace a family or jump to a living parent or offspring. |
| **Y** / **G** | Find the first shore or open the world journal. |
| **X** then **B** | Follow a frond carrier and inspect its grip. |
| **U** | Replay the first shared shelter. |
| **F8** | Take a clean photograph, even during a replay. |

**S keeps a permanent save.** Wild play keeps four autosaves per rule set in `Worlds96`. Save classic worlds before restarting or quitting. Use the build that made each earlier save.

For a particular sea, launch with `-LumeSeed=709`. **Showcase.cmd** opens a 2560 × 1440 window with denser shore plants and finer wakes. **Capture the tide in 4K.cmd** renders nine silent views. **W** switches off the storm in the classic crossing.

[The inspector](Notes/Images/Lumenlife-4-Hal.png) · [The atlas](Notes/Images/Lumenlife-7-Atlas.png) · [Tara and Eos](Notes/Images/Lumenlife-71-Tara.png) · [The population](Notes/Images/Lumenlife-81-Population.png)

</details>

<details>
<summary>Listen to the crossing and the creatures</summary>

Open **Listen to the sea.cmd** in the Windows build. Sea 709 begins underwater. Small pockets of air rise around Brin. After a few seconds the opening of Debussy’s *The Sunken Cathedral* comes into focus. When the first animal reaches land, the full chords return with the wide view of the coast.

![The sound mix over Sea 709, with separate controls for music, creatures and weather.](Notes/Images/Lumenlife-82-Mix.png)

Press **F9** to adjust the mix. Try **Enter** to hear another piece during live play. The music has its own clock, so you can speed up a sea without speeding up the performance. The sound of the animal follows the picture even in a slow replay.

- **Listen for Mara.** Open **Explore the Tide.cmd**, find the birth in the highlights and listen for a soft intake and a second wet release. A single tick contains the meal and the birth.
- **Hear both sides.** Open **Watch Tara and Eos.cmd** and press **F3**. A pursuit and a return drain can land on the same tick. Listen for the sharp contact against the rush from the other side.

[Sound controls](Notes/Guide.md#audio) · [Performances and historical scores](Bridge/Audio/Score.md) · [Creature and habitat sounds](Bridge/Audio/LifeSounds.md)

</details>

[Observer guide](Notes/Guide.md) · [Wild shore rules and survey](Notes/Tide.md) · [Build and verification](Notes/Build.md)

## Build and run

### Run the experiment without Unreal

On Windows x64, install PowerShell 7, Visual Studio 2022 with Desktop development with C++ and a Windows SDK. From the repository root, choose a check.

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
```

The first two commands write CSVs under `Saved/Trials/Replay` and `Saved/Trials/Probe`. Compare them with the [archived results](Notes/Data/6.0). To verify both README charts from the archive with Node.js alone, run `node Scripts/ResearchFigures.cjs`.

Run `./Scripts/Wild.ps1 -Count 64` for the wild survey or `./Scripts/Study.ps1` for all seven shelter conditions. The latter compares all 343 rows with the archive. Add `-ReportOnly` to summarise the archived shelter data without compiling.

### Play in Unreal Engine

The 9.6 reference build used Unreal Engine 5.8.4, MSVC 14.44 and Windows SDK 10.0.26100. Use a short checkout path. The compile step builds the native library automatically.

```powershell
./Scripts/Build.ps1 -Phase Compile
./Scripts/Build.ps1 -Phase Run -Width 1920 -Height 1080
```

For a Windows release, run `./Scripts/Build.ps1 -Phase Release` in the primary checkout. This rebuilds the project, checks the Shipping executables and tests the opening through the launcher. Double-click [Play Lumenlife.cmd](Play%20Lumenlife.cmd) at the repository root to run the staged build. The complete Windows package is in `Saved/Package/Windows`.

For a development build in a separate worktree, run `-Phase Compile` followed by `-Phase Package`. See [build, test and capture instructions](Notes/Build.md) for custom engine paths, benchmarks and cinematic capture.

### Follow a tick through the source

| Layer | Where to look |
| --- | --- |
| Life | [`engine.c`](Bridge/Core/engine.c) advances movement, feeding, social contact, births and deaths. |
| Social memory | [`social.h`](Bridge/Core/social.h) keeps the four local traces. [`LumeSocial.h`](Source/ThirdParty/Lumen/LumeSocial.h) exposes the last decision and retained encounters to the observer. |
| Learning | [`brain.h`](Bridge/Core/brain.h) reads the local scene, updates the recurrent actor and critic and samples controls. [`palm.h`](Bridge/Core/palm.h) adds grip and adjusts movement. |
| Experiments | [`Inquiry.inc`](Bridge/Inquiry.inc) supports the paired lesson replay. [`Lab.h`](Tests/Lab.h) selects alternative learning rules for the test programs. |
| Observation | [`History.inc`](Bridge/History.inc) records events alongside simulation checkpoints. [`LumenCore.h`](Source/ThirdParty/Lumen/LumenCore.h) exposes the native interface. |
| Genealogy | [`LifeLedger.cpp`](Source/Lumenlife/LifeLedger.cpp) remembers each entry and death. [`LifeQuery.cpp`](Source/Lumenlife/LifeQuery.cpp) and [`PopulationSeries.h`](Source/Lumenlife/PopulationSeries.h) calculate relatives and counts through the chosen tick. |
| Time | [`LumeClock.cpp`](Source/Lumenlife/LumeClock.cpp) drives live time and replay. [`SiteMemory.cpp`](Source/Lumenlife/SiteMemory.cpp) keeps the first shelter available beyond the ordinary five-minute window. |
| Sound | [`SeaSound.cpp`](Source/Lumenlife/SeaSound.cpp) places the sounds of the animals and mixes the habitat. [`LumeScore.h`](Source/Lumenlife/LumeScore.h) chooses the next piece and the rest between performances. |
| Opening | [FirstTide.cpp](Source/Lumenlife/FirstTide.cpp) connects the orbital camera to the same swimmer you follow during play. [FirstMind.inl](Source/Lumenlife/FirstMind.inl) reads one decision and shows a selection of its connections. |
| Presentation | [`Landfall.cpp`](Source/Lumenlife/Landfall.cpp) controls the camera. [`LumeShoal.cpp`](Source/Lumenlife/LumeShoal.cpp) draws the creatures. [`LumeHabitat.cpp`](Source/Lumenlife/LumeHabitat.cpp) builds the coast. |

The simulation uses a fixed step and strict floating-point arithmetic. Camera movement, weather and lighting leave the simulation’s random stream alone. That separation lets a headless test reproduce a moment you saw on screen.

## Release history

![Lightning over the coast as a Lume walks ashore in The First Shore, version 4.1.](Notes/Images/Lumenlife-4.1-First-Storm.png)

*The First Shore · 4.1. Switch the storm off with W and the crossing still happens.*

| Git tag | Release | What you can see |
| --- | --- | --- |
| `v1.0` | The First Tide | A C simulation running in WebAssembly. Watch creatures exchange light signals and leave traces in their environment. |
| `v2.0` | Landfall | The sea recedes. Follow a swimmer onto land and look for the first shore birth. |
| `v3.0` | Landfall | Step through neural decisions and remove groups of sensory inputs to see how a response changes. |
| `v4.0` | The First Tide and Landfall | The simulation moves to a native Windows build with a 3D Unreal Engine world, from orbit to the waterline. |
| `v4.1` | The First Shore | Return to the named crossing and trace nearby births, gifts and lessons through the journal. |
| `v5.0` | Civilisation | Lumes inherit reach and strength, drag materials and leave behind structures that can help another generation. |
| `v6.0` | What Zora kept | Replay a lesson twice, omit the imitation update in one world and compare the paths, meals and descendants that follow. |
| `v7.0` | The Hungry Tide | Watch inherited bodies change, follow predation and scavenging, and replay a wild world's highlights. |
| `v7.1` | The Long Watch | See both sides of a pursuit and compare learning, two-way drains and family histories across generations. |
| `v8.0` | Living Light | Watch a tide-lit bell and a wet shoreline, follow both sides of an exchange, and photograph a life in the wild. |
| `v8.1` | A Sea of Lives | Search the family tree, compare inherited traits and trace living populations through time. |
| `v8.2` | The Sounding Sea | Hear live music, distinct animal encounters and changing water, or choose your own mix. |
| `v8.3` | First Light | Fly from orbit to one living Lume and pause to see the neural decision that shaped its movement. |
| `v8.3.1` | A Lesson | See how Lumes learn from experience and from each other. The release build checks the launcher and its game executable. |
| `v9.0` | Second Nature | Watch Lumes learn from familiar neighbours, gifts, losses and shared meals in a Second Nature sea. |
| `v9.1` | Familiar Faces | Trace real separations, returns, meals and transfers from both animals’ perspectives. |
| `v9.2` | The Way Back | Follow visitors and see gaps in activity at shelters, feeding places and crossings. |
| `v9.3` | A Moment Ahead | Choose a persistent resolution and explore two recorded forecasts for Bela in the research guide. |
| `v9.6` | The First Neighbours | Follow the history of a shelter site through changes of material and visitors. |
| `v9.5` | A Light Between Us | Replay three turns with and without one neighbour’s light. |
| `v9.4` | The Cost of Thought | Compare siblings’ inherited tendencies and the decisions and lessons recorded in their lifetimes. |
