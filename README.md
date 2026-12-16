# Lumenlife

**What happened while you were asleep?**

Imagine leaving 30 luminous swimmers in a sea overnight. This morning there are 50, but the dashboard says they all descend from a single founder. Which family survived? What do its descendants do differently? You pick one on the map, open the world in 3D and follow it out of the water.

That’s the pleasure of **Lumenlife**, an artificial life game about discovering how far these creatures, called **Lumes**, can evolve on their own. Let generations pass in **Simulate**, step into **Explore** to watch a swimmer up close, then return to Simulate to see what its descendants do. Both views look into the same world. You might also wake up to an empty shore. **If the last Lume dies, the run is over.**

![A six-legged Lume walks out of the water onto the wet shore as lightning strikes across the bay.](Notes/Images/Lumenlife-8-Rain.png)

**Play for the surprises. Use them to teach artificial intelligence.** If a young Lume copies an adult and finds food, how would you tell whether copying helped? You can [follow one decision through the network](#inside-the-neural-network), make a prediction and [compare two versions of the same encounter](#did-the-lesson-help-zora).

**The long-term dream is to discover a village.** Today a Lume can move a frond, die, and leave shade that makes walking cheaper for another generation. What would it take for many such changes to add up to a shelter that others maintain, a village, perhaps even a city? We want to give Lumes the opportunity to surprise us. A settlement would mean far more if nobody told them to build one.

Eventually we’d love to see populations evolve in isolation on a finite planet and discover one another. We’re also interested in whether a GPU could run larger, more complex neural networks without losing the detail of individual decisions. **Today the simulation runs on the CPU.** Unreal uses the GPU to draw the world.

[Play](#how-do-i-play) · [Follow a decision](#inside-the-neural-network) · [Explore the research](#research) · [Build or contribute](#how-do-i-build-or-contribute)

## How do I play?

**Lumenlife 14.x Discovery · Deep Time** runs on Windows x64. Open **Lumenlife.exe** in the complete Windows package. Keep its folders together. In a source checkout, [build the game](#how-do-i-build-or-contribute) and open **Play Lumenlife.cmd**. The Simulate title bar shows the version and world name.

1. **Start a world.** Choose **New World** for the cinematic opening in 3D or **New World · Quick Start** to watch a new world at 1× in Simulate.
2. **Spot a change.** Watch the population and the number of surviving founding lines. Select a Lume on the map to see its age, energy and family while time keeps moving. Compare walking and swimming on **Movement**, or choose **Open in 3D** to visit at 1×.
3. **Trace a family or a decision.** Select **Family tree** (F5) to follow a branch or **Mind** (M) to inspect the network. Pick a row and choose **Turn** to see how senses and memory shaped the command. **Help** (F1) explains each signal. [Explore the whole network](Simulate/README.md#inside-a-decision).
4. **Follow a swimmer.** Use **Space** to run or pause and **5** to follow your selection. Fly with **WASD**. Hold the right mouse button to look around and release it for the cursor. Press **Ctrl+S** to save or **F11** to return to Simulate.

**The Discovery preview starts with its own save folder.** Earlier worlds stay with their original builds. In Simulate, **Settings → Exit options… → Exit without saving…** keeps your last save or autosave. **Load World** lets you reopen a world paused or permanently delete it and its recovery copy. One standalone engine keeps the same world alive across both views. The [Deep Time guide](Simulate/README.md) covers controls, background play, saves and limits.

## How does it work?

[**LumenCore**](LumenCore/README.md) simulates the world in C at **16 ticks per simulated second**. It controls the tide and food supply, moves the animals and runs their neural networks.

The [standalone engine](Simulate/Engine/Engine.cs) owns the clock, history and saves. Simulate shows the live map and charts. [Unreal Engine 5](Source/Lumenlife/README.md) reads observations from the same engine and renders the world. Switching views keeps your progress without replaying the visit.

The same C code runs our experiments without rendering a single frame. Given the same starting seed and rules, we can reproduce a decision you saw on screen. Then we can copy the world, switch off learning in one copy and follow both populations for generations.

### Inside the neural network

**There’s food off to one side. Which way should the Lume turn?**

A **controller** is the part of a Lume that turns what it senses into what it does. **Wild** is the set of rules used when you start a new world in Deep Time. So “the Wild controller” means the decision-making machinery inside **one** of those swimmers. Every Lume has its own copy, with its own memory and its own adjustable numbers.

A **neural network** is a collection of small calculations connected together. The result of one calculation can become an input to several others. Let’s follow a single turn from the water to the muscles.

#### 1. Turn the scene into numbers

Every six simulation ticks, or **0.375 seconds of world time**, a Lume takes a fresh reading. The [sensing code](LumenCore/Core/brain.h) expresses the scene relative to the direction the Lume is facing.

| What the Lume can sense | How the controller receives it |
| --- | --- |
| Is food close? | A number that grows as the food gets closer. |
| Is it ahead or behind? | A positive or negative number along the Lume’s forward axis. |
| Which side is it on? | A signed sideways reading. Move the food to the other side and the sign flips. |
| How much energy do I have? | The simulation subtracts 61 from the energy level and divides by 61. A reading of zero means 61 units of energy. |

These are four of **32 inputs**. Others include nearby movement, light signals, the previous turn and whether the Lume is on dry ground. One input always equals 1. Its connection lets the network have a starting preference even when the other readings are zero. This is called a **bias**.

#### 2. Give each signal a weight

A **weight** is a number that multiplies one input on its way to one result. Its size sets the strength of that connection. Its sign decides whether a positive input pushes the result up or down.

Imagine a simplified turn calculation with just two connections. These numbers are for illustration.

| Input | Reading | Weight | Contribution to the turn |
| --- | ---: | ---: | ---: |
| Food to one side | +0.60 | +0.80 | +0.48 |
| Previous turn | −0.50 | +0.40 | −0.20 |
| **Sum** | | | **+0.28** |

Now change **only the food weight** from +0.80 to +0.20. The food contributes +0.60 × 0.20 = +0.12. The previous turn still contributes −0.20, so the sum is +0.12 − 0.20 = **−0.08**. The food is in exactly the same place, yet the preferred turn has changed direction.

The real calculation uses more inputs. Here’s the operation, simplified from [`dot` and `sat` in the C code](LumenCore/Core/brain.h).

```c
float drive = 0;
for (int i = 0; i < count; ++i) {
    drive += input[i] * weight[i];
}
float preference = drive / sqrtf(1 + drive * drive);
```

The loop puts our weighted sum in `drive`. The last line uses an [**activation function**](https://en.wikipedia.org/wiki/Activation_function) to squeeze that sum into the range between −1 and +1. In C, `sqrtf` means “take the square root”. Here’s the same calculation with our numbers.

```text
preference = sum ÷ √(1 + sum²)
           = −0.08 ÷ √(1 + (−0.08 × −0.08))
           = −0.08 ÷ √(1 + 0.0064)
           ≈ −0.08 ÷ 1.0032
           ≈ −0.0797
```

Think of the turn preference as the position of a steering wheel. Zero means straight ahead. Positive and negative values steer in opposite directions. A **hard turn** means the preference is close to −1 or +1, asking the Lume to change direction almost as fast as it can.

**What if the Lume’s previous turn had been gentler?** Keep the food reading and both weights the same. Change only the previous turn reading from −0.50 to −0.25.

| Previous turn | Its contribution | Sum including food | Turn preference |
| --- | --- | --- | ---: |
| Original | −0.50 × 0.40 = −0.20 | +0.12 − 0.20 = −0.08 | −0.0797 |
| Gentler | −0.25 × 0.40 = −0.10 | +0.12 − 0.10 = +0.02 | +0.0200 |

The previous turn now pulls half as hard against the food. Its contribution went from −0.20 to −0.10, so the sum rose by **0.10**. That was enough to switch sides.

**Why does the same change matter less in a hard turn?** Near zero we divide by almost 1, so nearly the whole change reaches the steering wheel. Now imagine the food and all the other inputs except the previous turn contribute +2.20 between them.

Subtract 0.20 or 0.10 as before and the sums are +2.00 and +2.10. Put those through the formula and the preference rises from +0.8944 to +0.9029, a change of **less than 0.01**. The square root is now growing almost as fast as the sum, leaving little room to turn harder.

You’ve just seen the basic operation of an artificial **neuron**. Give another neuron the same readings but a different set of weights and it can produce a different answer. A group of neurons working side by side forms a **layer**.

#### 3. Remember something about the last decision

The previous turn is already one of the 32 inputs. But what if the Lume swam past a patch of food several decisions ago? How could that still influence which way it turns now?

A Lume carries **10 memory values** between decisions. Each memory cell sees the same 32 current inputs and the same 10 values saved from the previous decision. It uses its own weights to add them up and squeezes the sum just as we did for steering. That gives the cell a target.

Each cell moves partway towards its target. The [controller sets the pace](LumenCore/Core/brain.h) for each cell. The fastest covers **67.5%** of the gap at each decision, the slowest just **18%**.

Let’s follow the slowest cell. To keep the arithmetic simple, suppose the only input with any influence on this cell is the sideways food reading. Give that connection a weight of +1.25.

1. **Food in sight.** The weighted sum is +0.60 × 1.25 = +0.75. Using the same formula as before, the target is 0.75 ÷ √(1 + 0.75²) = 0.60. Starting at zero, the cell moves 18% of the way there and holds 0.18 × 0.60 = **+0.108**.
2. **Food out of sight.** The reading drops to zero, so the target does too. The cell moves 18% of the way back, keeping 82% of its old value. It still holds 0.82 × 0.108 ≈ **+0.089**.

How could that change a turn? Give the connection **from the cell to steering** a weight of +1. While the food is in sight, the first row of our steering table now gives −0.08 + 0.108 = **+0.028**. Once the food disappears, its direct contribution drops to zero, but the cell still adds **+0.089** to the turn sum.

At the next decision, all 10 cells use these updated values as inputs again. That feedback lets one sighting influence several decisions and makes this a [**recurrent neural network**](https://en.wikipedia.org/wiki/Recurrent_neural_network).

A cell has no assigned meaning such as “the last meal was here”. Which patterns persist depends on its weights. The simulation gives the network a way to remember. An experiment can tell us whether it uses that memory.

**Watch one cell change.** In **Simulate**, select a Lume on **Your World** and press **M** to open **Mind**. Pick a row under **Decisions** to hold the reading, then select cell **1** under **Memory now**. Hover over a circle, heading or table entry to see what it means.

![Mind highlights the paths into memory cell 1 and dims the rest of the network. The table lists each input, its weight and their product.](Notes/Images/Lumenlife-143-Memory.png)

*Lume #1, decision 34.* The sum is −0.4308, so the target is about −0.3956. Moving 18% of the way there takes the cell from **−0.0904 to −0.1453**. Notice how **Food to side** adds +0.1109 here. In [the turn calculation for this same decision](Notes/Images/Lumenlife-143-Turn.png), the same reading contributes −0.0961.

#### 4. Choose a movement and predict what it will be worth

The 32 inputs and 10 refreshed memory values now feed two parts of the network.

- The **actor** calculates four preferences. How much to turn? How hard to move? How to exchange energy on contact? How to signal with light? The Lume tries small variations by adding noise to each raw sum before squeezing it into range. This is **exploration**.
- The **critic** estimates future reward. Look under **Forecast** in Mind or [hover over the critic](Notes/Images/Lumenlife-143-Forecast.png). A turn can cost energy now and still lead to a meal later. The difference between what the Lume expected and how things turned out helps it learn which earlier choices to repeat.

When material is present, a separate [hand controller](LumenCore/Core/palm.h) can grip a frond and adjust steering and thrust. The [movement code](LumenCore/Core/engine.c) applies the commands. A Lume can turn towards food and still lose it to a quicker neighbour.

**Can you spot a turn that goes the other way?** Choose **Network** in **Mind** to see all the connections. A mint circle means a positive value. A negative weight can turn that value into an amber line, pulling the sum down. Compare **Turn** under **Preferences** with **Turn** under **Commands**.

![The full network shows an active hand controller. The Turn preference is positive in mint, while the Turn command is negative in amber.](Notes/Images/Lumenlife-143-Busy.png)

*Lume #86, decision 446 in another world.* The actor favours **+0.35**, yet the command is **−0.1512**. Both exploration and the hand can influence steering. The number of bright paths alone can’t tell us how much this Lume has learned.

#### Where do the 696 weights come from?

Each output has its own weight for every input it receives. For example, the connection from food direction to turning can be strong while the connection from the same reading to light is weak.

| Part of one Wild Lume | Numbers feeding each calculation | Calculations | Adjustable weights |
| --- | --- | ---: | ---: |
| Memory | 32 inputs + 10 previous memory values | 10 | 42 × 10 = 420 |
| Actor | 32 inputs + 10 refreshed memory values | 4 | 42 × 4 = 168 |
| Critic | The same 42 values | 1 | 42 × 1 = 42 |
| Hand | 8 material readings + energy, reach, strength and a constant + 10 memory values | 3 | 22 × 3 = 66 |
| **Total** | | | **696** |

![The recurrent layer updates ten memory values. The actor, critic and hand use them to produce commands and a reward forecast.](Notes/Images/controller.svg)

The [Second Nature experiment](Notes/Recognition.md) added four readings about previous encounters with a neighbour. Each of the four actor outputs and the critic gained four weights. That’s 20 more connections, bringing the total to **716** in that experiment.

### Actor–critic reinforcement learning

**Suppose a meal arrives three decisions after the turn that made it possible. Which weights should change?**

As a Lume moves, the simulation keeps a running **reward**. Food adds to it. Moving and signalling cost energy. At the next decision, the critic compares what it expected last time with the reward that arrived and what it now expects to come. The difference is called the **prediction error**.

Here is the calculation in [`respond`](LumenCore/Core/brain.h), with descriptive names.

```text
new_estimate = reward_since_last_decision / 11 + 0.96 × current_forecast
prediction_error = clamp(new_estimate − previous_forecast, −1.5, +1.5)
```

Suppose the Lume gained 6.16 units of energy from a meal after paying its movement costs. Its critic now forecasts another 0.25 in reward. How do we put those two numbers together?

1. **What just happened?** Divide the energy gain by 11 to put it on the critic’s scale. That gives 6.16 ÷ 11 = 0.56.
2. **What might come next?** The controller gives future rewards a little less weight. It counts 96% of the current forecast, so 0.96 × 0.25 = 0.24.
3. **Was that better than expected?** The new estimate is 0.56 + 0.24 = **0.80**. If the previous forecast was 0.50, the error is 0.80 − 0.50 = **+0.30**.

If the Lume had expected 1.00, the very same outcome would give 0.80 − 1.00 = **−0.20**. Even a meal can be a disappointment. The `clamp` keeps errors between −1.5 and +1.5, so neither example hits the limit.

Each weight has an **eligibility trace**, a fading record of how it contributed to recent decisions. The error acts on those traces. A better-than-expected outcome tends to make the sampled action more likely in similar circumstances. A worse outcome nudges the other way. The critic also adjusts its predictions.

A motor trace keeps **84%** of its old value at each decision before adding the latest contribution. Follow just the part left by one turn. After two decisions, 0.84 × 0.84 ≈ 0.71 remains. After four, 0.84⁴ ≈ 0.50. That’s how a turn can still get credit for a later meal, though unrelated movements can get credit too.

![An action leads to gains and costs. At the next decision the prediction error changes weights through the traces left by earlier decisions.](Notes/Images/learning.svg)

**Two kinds of memory are at work.** The ten recurrent values influence what the Lume does next. The traces influence what it learns from the outcome. The engine [makes its forecast before updating the weights](Notes/Research.md#how-a-decision-changes-the-network), then recalculates memory from the same incoming readings before choosing the next action.

### Did the lesson help Zora?

A Lume can also learn by **imitation**. In [an earlier experiment in Opal Deep](Notes/Research.md#one-turn-from-input-to-motion), a young Lume called Zora copies an adult called Hal shortly after he takes energy from her. Hal’s turn is negative. **Will Zora actually turn the same way?**

At tick 6,070 we replayed the encounter twice. Zora chose Hal in both copies. In one copy we prevented the lesson from changing her movement and grip weights. Her sensory readings, incoming memory and random variation were identical. Here are the [recorded turns](Notes/Data/6.0/Decision.csv) and [meal counts](Notes/Data/6.0/Outcomes.csv).

| What happened | Lesson applied | Lesson withheld |
| --- | ---: | ---: |
| Zora’s preferred turn | −0.3259 | −0.3080 |
| Turn after exploration | +0.3038 | +0.3217 |
| Final turn after the hand adjustment | +0.3245 | +0.3408 |
| Meals in the next 12 seconds | 3 | 2 |
| Meals in the next minute | 6 | 6 |

**How did a negative preference become a positive turn?** The actor adds exploration to the **raw sum**, before squeezing it into range. We can retrace the first two rows in the “Lesson applied” column.

1. Work backwards from the recorded preference. Reversing the steering formula gives us the raw sum, −0.3259 ÷ √(1 − 0.3259²) ≈ **−0.3447**.
2. Add the random variation recorded in the `noise` column for steering (axis 0). That gives −0.3447 + 0.6636 = **+0.3189**.
3. Apply the steering formula as usual. The result is 0.3189 ÷ √(1 + 0.3189²) ≈ **+0.3038**.

The lesson pulled Zora’s preference towards Hal’s. The same +0.6636 sent her **the other way in both copies**. A small difference in the final turn changed her route, and she reached an extra meal early. By one minute the meal counts were equal.

![Zora’s routes diverge. At 12 seconds she has absorbed 45 units of food energy with the lesson and 30 without it. At 60 seconds both copies reach 90.](Notes/Images/zora.svg)

**Try this in a classroom.** Cover the last two rows and ask what evidence would convince you that imitation helps. Reveal the 12-second result first, then the minute. Would you change your answer? Reproduce the experiment with `./Scripts/Intelligence.ps1 -Test Replay`.

### What survives a generation?

**Learning** changes a Lume’s weights while it lives. **Evolution** changes the population as some Lumes leave more descendants than others. In Lumenlife, the two interact through an explicit inheritance rule.

A child starts from its parent’s birth weights and retains part of the changes the parent acquired during life. The [inheritance code](LumenCore/Core/brain.h) uses 52% of the change in memory weights and 68% of the change in motor weights. The [hand](LumenCore/Core/palm.h) uses 60%.

Take the connection from food to steering. Suppose the parent was born with a weight of +0.80 and learned to reduce it to +0.20. The **change** was −0.60. The child keeps 68% of that change, or −0.408. That gives +0.80 − 0.408 = **+0.392** before the simulation scales the weight and adds a small random mutation.

The child starts with fresh memory, a fresh critic and empty learning traces. It can inherit a tendency to turn without inheriting the experience that shaped it.

Lumes also inherit a changed shoreline. Shade lowers the energy cost of walking. A Lume gets no bonus for building, yet another can benefit from its work. In the [shelter experiments](Notes/Study5.md), Lumes made useful placements in all 48 worlds, even when we froze the hand controller’s weights. Whether they learn to become better builders remains open.

## Research

Across two field studies we ran **2,156 world simulations** spanning **1,600 simulated hours** and **1,167,181 births**. We started **1,078 pairs of worlds** with matching animals and terrain. In each pair we changed one rule and let the populations diverge.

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

**Build the game.** Add Unreal Engine 5.8 and its [Windows prerequisites](Notes/Build.md#build-on-windows). Use a short checkout path. The compile step builds the native library too. The desktop also uses .NET Framework 4.8 and its 64-bit C# compiler.

```powershell
./Scripts/Build.ps1 -Phase Compile
./Scripts/Build.ps1 -Phase Package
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
