# Lumenlife

**Lumenlife is an artificial life game. Follow one creature from birth to death, then watch what its descendants do with the world it leaves behind.**

Each wild sea starts with 30 luminous creatures called Lumes. As the tide recedes, swimmers have to walk on the limbs they used to paddle. Two Lumes can open a pearl together or steal energy from each other. On shore they can drag wet fronds together to form a shelter. Each has its own neural network and learns as it goes.

You’re the observer. Pick a swimmer, slow time and watch it make a decision. Wind back ten seconds to see what it sensed. Then speed through generations, find its children in the family tree and see which traits survived.

[How it works](#inside-a-lume) · [Research](#research) · [Highlights](#highlights) · [Play on Windows](#watch-a-world) · [Build from source](#build-and-run) · [Releases](#release-history)

**Would a longer hand have caught the reed?** Open **Home → U**, press **A**, then step back once with **←**. Fenn missed by 0.00261 units. Try **C** to give Fenn just one trait from Kit, the parent. [See what that changed](#the-living-blueprint) or [follow Tavi's reed to a meal](#within-reach).

![A translucent, six-legged Lume steps onto the wet shore as lightning strikes beyond the bay.](Notes/Images/Lumenlife-8-Rain.png)

*The same animal that swims beneath the surface can carry its weight on land. On shore, even a patch of shade changes how far its energy will take it.*

## Inside a Lume

A **C simulation** runs the sea at 16 ticks per second. **Unreal Engine 5** takes you from orbit to the waterline and draws the signals passing through the animal you’re following. The camera reads the simulation without using any of its random numbers. Run the same seed and rules without graphics and you can reproduce a turn you saw on screen.

![A swimming Lume surrounded by the inputs, ten memory cells and four outputs of its own neural network.](Notes/Images/Lumenlife-83-Brin.png)

*Press **Space** during the opening to [freeze a real decision](Notes/Guide.md#watch-a-decision). The lights on the left show what came in. The four on the right show what the Lume did.*

Every **375 milliseconds**, each Lume makes a new choice.

1. **Sense and remember.** A recurrent neural network combines 32 inputs with ten memory cells. A food light straight ahead can provoke different turns depending on what happened on the way there.
2. **Act.** The network controls turning, speed, energy exchange and light. Near a frond, a second controller handles grip and adjusts the animal’s movement.
3. **Learn.** One part of the network predicts future reward. A meal, a costly chase or a cheaper walk through shade can upset that prediction. The difference changes the weights behind recent decisions.

A young Lume can also **copy an adult**. At birth it inherits a mutated version of its parent’s starting network plus part of what the parent learned. Its own memories start empty. Bodies evolve too. Heavier armour protects a Lume from losing energy on contact, but slows it down.

There’s no command for “hunt” or “build”. A Lume can pull a frond across the shore. If another animal walks in its shade, the walk costs less energy. The game recognises shared shelters, but gives no bonus for building one. **Can a behaviour like that spread through a population?**

In the optional [Body study](Notes/BodyMechanics.md), each family can pass down a different division of strength among two to four pairs of limbs. A pair occupied with gripping can’t paddle at the same time. You can watch a Lume shift its weight, then compare its children at the same age. An upright moment under load is a change in posture. Finding out whether an inherited shape helped a family survive takes many more observations.

<details>
<summary>Explore the network, reinforcement learning and inheritance</summary>

![The recurrent layer has 420 weights, the actor and critic have 210 between them and the hand adds 66.](Notes/Images/controller.svg)

An ordinary Lume has **696 adjustable weights**. In the optional **Second Nature** mode a Lume keeps fading records of up to five neighbours. Past sightings, gifts received, energy lost and shared meals with the nearest visible neighbour feed directly into the four motor outputs and the reward predictor. That adds 20 weights, bringing the total to **716**.

![How movement, energy costs and prediction error feed back into the next decision.](Notes/Images/learning.svg)

The actor chooses a movement with some random exploration. The critic estimates future reward. A fading record called an *eligibility trace* lets feedback reach several decisions back. The learner can therefore adjust a turn even if the meal comes later.

At birth, the child receives 52% of the parent’s lifetime changes to recurrent weights, 68% for motor outputs and 60% for the hand, subject to damping and limits. The critic and learning traces reset. The [implementation notes](Notes/Research.md#how-a-decision-changes-the-network) walk through one update.

Press **F12** during play to [experiment with a decision](Notes/Learn.md). Silence one connection or clear a memory, predict the result and press **Space** to check. **Esc** returns to your sea.

</details>

## Research

### What did the reeds change?

| Observation | What the comparison showed |
| --- | --- |
| [A held reed moved food](Notes/ReedOutcomes.md) | In 106,215 moves, the holder gained immediate reach 241 times and lost it 6,961 times. A particular meal can depend on a push even when the wider feeding benefit is uncertain. |
| [A Lume tried again](Notes/Attempts.md) | Suki’s long sweep ended in a meal. The [practice comparisons](Notes/Practice.md) did not establish a learning or teaching advantage. |
| [A shelter grew](Notes/Service.md) | A guest saved energy under a rejoined piece. The earlier break left other cover in place, so we couldn’t establish that the work restored a lost service. |
| [Animals travelled between sites](Notes/Routes.md) | The four replayed seas contained 45 journeys. Two travellers carried a reed throughout. Two others took shade at both ends with each exposure entirely inside the relevant visit. |

The longer question is whether tool use, construction and eventually cities can emerge from ordinary decisions. The [six pairs of sites](Notes/Districts.md) all lacked a second verified function. [Interrupting shade at one site](Notes/Settlement106.md) did not establish that another depended on it. The game shows the paths and leaves the question open.

### Two earlier field studies

**2,156 world simulations · 1,600 simulated hours · 1,167,181 births**

Two field studies alone cover **66 days and 16 hours** of simulated life across **1,078 pairs** of seas. Each pair began with the same animals and terrain. We changed one rule, then let both populations live with the consequences.

| Field study | What changed between the two seas? | Runs | Simulated hours | Births |
| --- | --- | ---: | ---: | ---: |
| [The Long Watch](Notes/LongWatch.md) | Could the animals change their neural weights during life? | 108 | 576 | 475,424 |
| [Second Nature](Notes/Data/9.0/Field/README.md) | Could they remember different kinds of encounters with each neighbour? | 2,048 | 1,024 | 691,757 |

One of the day-long seas reached **generation 758**. The half-hour Second Nature comparison recorded **329,552,514 individual decisions** across both sets of rules.

<details>
<summary>Check the totals against the raw records</summary>

The Long Watch ran [48 pairs for three hours](Notes/Data/7.1/Survey/Field.csv) and [six pairs for 24 hours](Notes/Data/7.1/Day/Field.csv). Second Nature ran [1,024 new pairs for half an hour](Notes/Data/9.0/Field/Confirmation/Field.csv). Each pair contributes two runs. The hours measure time inside the seas.

Each file contains cumulative checkpoints. Take only the last row for each seed and rule setting, then sum `births` and, in the Second Nature file, `decisions`. The final ticks are 172,800, 1,382,400 and 28,800 respectively. The totals exclude development runs, repeat analyses and short replays.

</details>

### How do you tell learning from luck?

If a population gets better at finding food, perhaps the best foragers simply had more children. To see what an individual learned, we can put the **same animal back in the same situation** and change one thing about its past.

| Question | Experiment |
| --- | --- |
| Can a Lume learn when the reward comes late? | [8,192 experiments](Notes/Research.md#can-we-show-learning-on-a-controlled-task) tested one network at a time. Together they covered **2,031,616 decisions** with memory gaps, delayed rewards and changing rules. |
| Does an adult pursue prey better than it could at birth? | [220,944 paired trials](Notes/LongWatch.md) tested adults on a moving course. [50,342 pairs of six-second replays](Notes/Data/7.1/Survey/Forks.csv) kept their actual neighbours and memories intact. |
| Does practice make a better builder? | [343 shelter runs](Notes/Study5.md) varied grip, learning, imitation, inheritance and shade across seven conditions. |
| Can a neighbour’s light change a turn? | In [11,429 decisions](Notes/Transmission.md) we hid one sender’s pulse from one receiver and replayed the turn. |

These experiments count separately. Many revisit a moment in an existing sea.

<details>
<summary>See the results, including experiments that changed our minds</summary>

**Delayed rewards.** With two unrelated decisions between a turn and its reward, the learner chose correctly **68.8%** of the time. A network with fixed weights scored **50%**. When we let earlier decisions keep their influence for longer, performance improved at a delay of eight decisions and got worse at two.

![Longer traces raised accuracy from 54.0% to 57.5% at a delay of eight decisions, but lowered it from 68.8% to 65.6% at two.](Notes/Images/credit.svg)

Across 32 matched seeds the longer trace helped when a rich food patch suddenly moved. In ordinary seas the animals ate less per second of life and had fewer offspring. [We kept the original learner.](Notes/Research.md#which-changes-earned-a-place-in-the-game)

**Social memory.** In a [controlled test](Notes/Recognition.md) Lumes learned to distinguish a neighbour who gave them energy from one who shared meals. In the field, 872 ordinary seas and 848 Second Nature seas reached a shared shelter by minute 12. By minute 30, **1,023 of 1,024** in each group had one. We couldn’t rule out a delay large enough to matter [early in the run](Notes/ShelterTiming.md), so Second Nature remains optional.

**Forecasts.** In 13 similar situations, a Lume had made contact with a neighbour every time. On the next pass the model predicted another encounter and got it wrong. Overall, a simple distance check beat the predictor. [Try the forecast before revealing the outcome.](Notes/Forecasts.md)

**How fast can a busy sea run?** At 10×, the live clock kept up with 160 simulation ticks per second in four short tests. In the busy Second Nature test at 10×, advancing the sea took 0.76 ms of a 15.02 ms game-thread frame. The [performance review](Notes/Performance97.md) shows where the time went and why we kept the existing renderer.

The research archive also covers [how quickly memories change](Notes/Adaptation.md), [finding the way back](Notes/Landmarks.md), [what siblings inherit](Notes/Cognition.md) and [earlier studies of social behaviour](Notes/EarlierStudies.md).

</details>

## Highlights

### One lesson, two paths

**Hal took energy from Zora. Less than a fifth of a second later, she copied the very movement he’d just used.**

What did she get out of it? We went back to the instant before the lesson and ran the sea twice. Both Zoras saw Hal and chose to copy him. Only one kept the change to her network.

The lesson nudged her first turn from **+0.3408** to **+0.3245**. Twelve seconds later, the Zora who copied Hal had eaten **three meals**. The other had eaten **two**.

![Zora’s two routes diverge. After twelve seconds she has collected 45 food energy with the lesson and 30 without. Both paths reach 90 by one minute.](Notes/Images/zora.svg)

After a minute both had eaten six meals, and the Zora who copied Hal had **less energy left**. By then a birth had changed the order of random events in the two seas. We can trace the first turn directly to the lesson. A minute later we’re watching two different histories unfold.

**Replay it.** Open **Watch Zora.cmd** and press **X**. Compare twelve seconds with **3**, a minute with **4** and the 3D replay with **V**. [Trace the turn through the code](Notes/Research.md#one-turn-from-input-to-motion) or [inspect both paths](Notes/Data/6.0/Paths.csv).

### The chase that went both ways

Tara chased down Eos and took **15.18 energy**. In the very same tick Eos took **16.05** from Tara. Just **6.75 seconds later**, Eos was chasing Tara. Again, both took energy.

![Tara catches Eos underwater. The replay records energy flowing in both directions at contact.](Notes/Images/Lumenlife-71-Tara.png)

That exchange made us look again at what we called a successful hunt. In the three-hour seas with learning enabled, **59.2% of successful pursuits** ended with the target taking energy back on the same tick.

Across the same survey, seas with learning recorded **13.4% more successful pursuits** per hour of Lume life than seas with learning frozen. Did individual adults become better hunters? We replayed 50,342 scenes with each adult’s current network and again with its birth weights. In **397** scenes only the experienced version succeeded. In **394** only the birth version did. A difference of just three.

**Replay it.** Open **Watch Tara and Eos.cmd** and press **F3**. [See both transfers](Notes/Data/7.1/Survey/Tara.csv) or [read the hunting study](Notes/LongWatch.md).

### A shelter outlives its maker

Vika first visited the shelter as a guest. She walked in the shade of a frond that another Lume had moved. Later she dragged in a frond of her own, adjusted it and died.

**Three quarters of a second after Vika died, the shelter helped her child, Alea.**

![Vika grips a long, veined frond and pulls it across the shore.](Notes/Images/Lumenlife-5-Vika.png)

We replayed a single tick of Alea’s visit with the moved fronds in exactly the same positions and switched off their shade. Alea made the same movement, but it cost her more energy. We could measure what Vika left behind. Establishing that Lumes learn to build proved harder. In [48 matched pairs](Notes/Study5.md), 37 seas produced a shared shelter when Lumes could learn to adjust their grip and 35 did when we froze the grip weights.

**Find the shelter.** Save with **S**, then press **D** to start the classic Opal Deep film. Once the shelter forms, **U** replays it. [Follow Vika and Alea in the event log](Notes/Data/5.0/Encounter.csv) or [see how the shade test works](Notes/Study5.md).

### One flash reverses a turn

Nilo flashed. Esme turned. When we hid just Nilo’s pulse from Esme, **she turned the other way**. We tried again, this time letting a one-second-old pulse reach her. She turned in the original direction.

Across 96 seas, hiding one sender’s light reversed **375 turns**. It happened in every sea we tested. We could show that one Lume’s light changed another’s movement. We couldn’t show that seeing it reliably earned the receiver more food.

**Try it.** Press **F12**, then **7**. Pick one of three encounters and predict the turn before pressing **Space**. [Explore the light and teaching experiments](Notes/Transmission.md).

## Watch a world

**Lumenlife 13.6 · Lucky Thirteen** runs on Windows. Start **Lumenlife.exe** in the [Windows package](Notes/Build.md#keep-the-primary-checkout-current) or [build from source](#build-and-run).

Press **8** during live play to advance by 10 minutes, an hour, six hours or continuously at **100×** or **300×**. The overview shows the actual speed. Save first if you want to return to the start of the jump. Read the [Windows review](Notes/Review129.md) for measured rates and busy-world limits.

Start in **Free roam**. Drag with the middle mouse button or use **Shift + arrows** to move across the sea. Choose **Look closer → Just now** to replay up to six seconds and **Return to my view** to pick up where you left off.

Ordinary wild is the default. The guided recordings run on separate copies. Older saves open in the game version that made them.

1. **Follow a life.** Click a swimmer or press **Tab** to select one. Press **5** to follow. Use **Space** to pause and **I** to compare how its inherited and current networks respond to the same scene.
2. **Catch what you missed.** Press **A** for recent encounters or **Z** for a lesson. In live play, the arrow keys **←** and **→** move through history in ten-second steps. **End** brings you back.
3. **Find the next generation.** Press **F5**, choose **Siblings** on a life card and compare the lessons each child has copied. **F6** shows how the whole population has changed.

![The family tree connects Willa with her parent Lyra, her sibling Theo and her three children.](Notes/Images/Lumenlife-81-Family.png)

*Ten minutes into this sea, only five of the 30 founding lines still have living members. One family accounts for 18 of the 38 survivors. Open **Explore Willa.cmd** to meet them.*

### A Taste for Light

![Bram just before the first grain, with the two food counts on the left and the family and decision panel on the right.](Notes/Images/Lumenlife-112-Bram.png)

Start **Meet Bram.cmd**. One tick from now, Bram will eat a grain. Press **Space** to watch. The inspection panel (**I**) shows what he keeps from grains and flecks. **Home → J** starts a new experimental Two Lights sea with a different seed.

In **Home → F**, follow one light from its arrival to a swimmer’s mouth. Press **M**, then **C**. These [recordings](Notes/MealRecord.md) use copies of earlier meals. **Tab** switches lights. The same digestive change gives Bram more from a grain and less from a fleck.

The sea seed assigns profiles to existing lights. There’s no extra food and feeding is automatic. The [48-sea study](Notes/MealField.md) found the trade-off in every sea. Population effects remain uncertain, including a possible loss of shared shade. Ordinary wild remains the default.

Two Lights can run less smoothly in some seas. The [Windows checks](Notes/Performance112.md) found slower frames in Sea 91638 at all four speeds. The simulation kept pace in every live 10× test.

### Happy Accidents

**Home → K** opens a family from Sea 71013. What if a tip copied itself at birth? The two tips share one spot at first. Press **Tab** to see them separate, then press it again to see which one survives. The dates and family are real. The extra tips are a projection.

Press **C** to try two grips from another sea. **Space** plays a turn. Switch hands with **1–4** at any step. Can both tips move a reed farther than one? Try **Tab** for a grip that comes loose. [The trials](Notes/TipTrials.md) found changes in rotation, and every successful split had a one-tip match. Live Lumes keep a single tip.

### The Living Blueprint

![Yael holds reed 157 on shore. The comparison shows the original hand inside the pickup radius and the neutral copy outside it.](Notes/Images/Lumenlife-110-Yael.png)

Fenn is nine ticks past maturity when the hand closes around reed 55. On the previous tick it closed on empty water. In **Home → U**, use **A** for the adult grip and **←** for that earlier attempt. Press **C** to try Kit’s reach. On the same turn, with the same reed, the copy reaches it. Press **→** to see Fenn catch it unaided a sixteenth of a second later.

**J** takes you to Fenn’s first juvenile grip. **B** shows Kit and Uma at the same date. **M** models all three at the same stage of growth. In a Working Shore sea, try **F5 → B → U** with a family of your own. [How the recording was checked](Notes/BlueprintField.md)

From the recorded family, press **I** for a separate experiment with inherited growth. Yael inherited a longer, narrower hand from Bria and passed the same growth instruction to Silva. Press **1** for the reed Yael caught and **2** for the one Silva missed. Removing the change on copies reversed both outcomes. This tests two grips. It leaves open whether the change helped the family survive.

**Home → E** starts an optional Endless Forms sea. Try **F5 → B → U** to inspect a family’s growth. In [48 paired seas](Notes/BlueprintField.md#what-happened-when-growth-was-inherited), inherited changes gained 2,385 grips and lost 2,747 on otherwise identical attempts. The study found no clear reproductive advantage for longer hands.

Some seeds become much busier under these rules. On the [test machine](Notes/Performance110.md), one sea with only three Lumes on Working Shore held about sixty in Endless Forms. Frame times rose at every speed in that sea.

### Cities of the Tide

![Grace’s path between two shade visits on the left and the same animal under frond 176 at tick 22,270 on the right.](Notes/Images/Lumenlife-106-Grace.png)

Open **F7 → J · Journeys**. **Tab** switches between your sea and the recorded example. In Sea 71014, press **Space** to watch Grace #312 leave one shelter and reach another. Grace found shade at both ends and went 50 ticks without any in between. Try **V** for a closer look.

From Grace, press **Page Up** once. Asa #280 carried reed #91 back the other way. Step through the arrival at 22,080 and the placement at 22,095. The new position [moved shade between the two sites](Notes/Footprint.md). **Esc** returns to the [original selection in Places](Notes/Guide.md#journeys).

### What Survives

Press **F7**, then **L**. Finn’s last reed joined a shelter on the tick he died. Step back once to see it in his grip. **Page Down** jumps to a visitor who was born later and took shade there. **Tab** opens the next [shelter history](Notes/Guide.md#what-survives).

### The Short Crossing

Choose **Home → H · Crossing study**. Watch Opal use two linked reeds, swim the gap and reach the far bank. Press **V** to follow the route from above. Press **C** to compare a copy with Opal’s footing assistance removed. The [five routes](Notes/Guide.md#the-short-crossing) include a retreat and a trip that costs more with support.

### Where Food Gathers

Choose **Home → G · Drift study**. A Lume let go of reed #136 more than twenty seconds ago. The current is still pushing food against it. Press **C** to see where that same light goes when it can slip past this reed. **Tab** follows another light to a [visitor’s meal](Notes/Guide.md#where-food-gathers).

### A Second Try

Choose **Home → V** and press **Tab** three times to [follow Suki in Sea 709](Notes/Guide.md#a-second-try). Use **Page Down** to go from an empty hand to a single push, then to a long sweep. Suki lets go and eats the light. Would Suki still have eaten [without the last push](Notes/Attempts.md#a-useful-failure)?

### The Weight of a Reed

![Pippa Bloom stands on one pair and holds a reed in the other beside the water in Sea 709.](Notes/Images/Lumenlife-101-Pippa.png)

Open **Meet Pippa.cmd** in the Windows package. Pippa is leaning back over one supporting pair, carrying a reed with the other. Press **Space** to see the posture change on release. **Meet Gale.cmd** opens a different carry in the same sea. Gale grips with the middle of three pairs and stays level.

Press **F5 → B** to [compare three generations](Notes/Guide.md#the-weight-of-a-reed). **M** lets you compare them at the same stage of growth. The [body experiment](Notes/BodyMechanics.md) stays separate under **Home → P**. In [48 paired seas](Notes/BodySelection.md) the animals earned 37% fewer shared shade credits than in Working Shore. Neither carry establishes that an upright gait evolved.

### Within Reach

![Tavi grips reed 51. A yellow dashed line and a solid mint line trace the reed and food light before and after a push in Sea 71028.](Notes/Images/Lumenlife-100-Tavi.png)

Open **Home → V** to watch Tavi pull a reed past a food light. Press **→** to step forward, then click the reed to see where it started. Tavi eats on the next tick. On a [matched copy](Notes/ReedOutcomes.md) without the final push, the same light stays uneaten for six seconds. **Tab** shows two more encounters, including a near miss.

**Home → W** starts a [Working Shore experiment](Notes/Guide.md#follow-a-reed). Reeds moved food out of their holders’ reach far more often than into it. [Across 48 seas](Notes/WorkingShore.md), the evidence for an overall feeding benefit remains inconclusive. Ordinary wild is still the default.

### The First Neighbours

What happens at a shelter after the last visitor leaves? Press **F7**, choose **Q** for shelters, select a visit and press **R**. [Place history](Notes/Continuity9.md) follows that spot through repairs, empty stretches and new arrivals, even after the original fronds are gone.

In one sea, Finn carried a frond for over three minutes. When he died his grip released and the frond joined a shelter. Later, its shade helped **a guest born after Finn died**. [Follow the repair and the later visit](Notes/Continuity9.md#the-guest-carrying-a-frond).

### Meet a familiar neighbour

Start **Second Nature** with **Home**, then **B**, or open **Start Second Nature.cmd**. Press **F10** to see whom your Lume remembers. Ordinary wild seas use the original rules.

For a guided example, open **Meet Otis.cmd** and select Bela. She has given Otis energy and taken several times as much from him. Press **H** to see their encounters, **R** to find returns after a separation and **V** to read the story from her side.

![Otis’s memory of Bela, including gifts, losses and the effect of recall on his last decision.](Notes/Images/Lumenlife-90-Otis.png)

[Follow the pair through time](Notes/FamiliarFaces.md) · [Explore the observer guide](Notes/Guide.md) · [Change display settings](Notes/Display.md)

<details>
<summary>More guided starts in the Windows package</summary>

| Open | What to look for |
| --- | --- |
| **Meet Yael.cmd** | Open a playable Endless Forms sea with reed 157 in Yael's grip. Use **F5 → B → U** to follow the growth instruction. |
| **Meet Brin.cmd** | Descend from orbit into Sea 709. Pause as the lights trace a decision through Brin’s network. |
| **Explore the Tide.cmd** | Find Mara’s birth in the highlights. A meal and a birth can happen on the same tick. |
| **Listen to the sea.cmd** | Follow Brin underwater. Open the mix with **F9** and press **Enter** during live play to request another piece. |
| **Showcase.cmd** | Explore the shore at 2560 × 1440 with denser plants and finer wakes. |
| **Capture the tide in 4K.cmd** | Render nine silent views of the coast. |

For a repeatable start, launch with `-LumeSeed=709`. The seed determines the starting world. Its history depends on the rules you choose.

</details>

<details>
<summary>Controls, photographs and saves</summary>

| Key | While observing |
| --- | --- |
| **1 – 4** | Set the speed to ¼×, 1×, 3× or 10×. |
| **F2** / **F3** | Toggle captions or watch highlights from this sea. |
| **F4** | Open the pursuit log. Press **E** to cycle through the study. |
| **F7** | Open [Places](Notes/Guide.md#places). Inside Places, **J** opens Journeys and **L** opens What Survives. |
| **F8** | Take a clean photograph, even during a replay. |
| **F** / **J** | Trace a family or visit a living parent or child. |
| **Y** / **G** | Find the first shore or open the world journal. |
| **X** then **B** | Follow a frond carrier and inspect its grip. |
| **T** / **D** | Restart the classic opening or the Civilisation film. Save first. |
| **Home** / **N** | Browse saved worlds or start a new wild sea. |
| **Esc** | Close a panel or open Settings during play. A resolution preview reverts after 15 seconds unless you confirm it. |

**S keeps a [permanent save](Notes/Guide.md#worlds-and-saves).** Wild play keeps four automatic saves per rule set in `Worlds136`. Save classic worlds before restarting or quitting. Use the build that made each earlier save.

[The inspector](Notes/Images/Lumenlife-4-Hal.png) · [The atlas](Notes/Images/Lumenlife-7-Atlas.png) · [The population](Notes/Images/Lumenlife-81-Population.png) · [All controls](Notes/Guide.md)

</details>

<details>
<summary>Listen to the crossing and the creatures</summary>

Open **Listen to the sea.cmd** in the Windows build. Sea 709 begins underwater. Small pockets of air rise around Brin. After a few seconds the opening of Debussy’s *The Sunken Cathedral* comes into focus. When the first animal reaches land, the full chords return with the wide view of the coast.

![The sound mix over Sea 709, with separate controls for music, creatures and weather.](Notes/Images/Lumenlife-82-Mix.png)

Press **F9** to adjust the mix. With the mix open during live play, press **Enter** to hear another piece. The music has its own clock, so you can speed up a sea without speeding up the performance. The sound of the animal follows the picture even in a slow replay.

- **Listen for Mara.** Open **Explore the Tide.cmd**, find the birth in the highlights and listen for a soft intake and a second wet release. A single tick contains the meal and the birth.
- **Hear both sides.** Open **Watch Tara and Eos.cmd** and press **F3**. A pursuit and a return drain can land on the same tick. Listen for the sharp contact against the rush from the other side.

[Sound controls](Notes/Guide.md#audio) · [Performances and historical scores](Tools/Audio/Score.md) · [Creature and habitat sounds](Tools/Audio/LifeSounds.md)

</details>

[Observer guide](Notes/Guide.md) · [Wild shore rules and survey](Notes/Tide.md) · [Build and verification](Notes/Build.md)

## Build and run

### Run the experiments without Unreal

**With Node.js alone**, run `node Scripts/ResearchFigures.cjs` to check the archived controller counts and both research charts.

**To rerun the simulation** on Windows x64, install PowerShell 7, Visual Studio 2022 with Desktop development with C++ and a Windows SDK. From the repository root, choose a check.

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

# Replay Tavi’s encounter and verify the eight recorded journeys
./Tests/Tools/Run.ps1 -At 71028,23838,51,172
./Tests/JourneyStudy/Run.ps1
```

The first two commands write CSVs under `Saved/Trials/Replay` and `Saved/Trials/Probe`. Compare them with the [archived results](Notes/Data/6.0).

Run `./Scripts/Wild.ps1 -Count 64` for the wild survey or `./Scripts/Study.ps1` for all seven shelter conditions. The latter compares all 343 rows with the archive. Add `-ReportOnly` to summarise the archived shelter data without compiling.

### Play in Unreal Engine

The Windows build uses Unreal Engine 5.8, MSVC 14.44 and Windows SDK 10.0.26100. Use a short checkout path. The compile step builds the native library automatically.

```powershell
./Scripts/Build.ps1 -Phase Compile
./Scripts/Build.ps1 -Phase Run -Width 1920 -Height 1080
```

For a Windows release, run `./Scripts/Build.ps1 -Phase Release` in the primary checkout. This rebuilds the project, checks the Shipping executables and tests the opening through the launcher. Double-click [Play Lumenlife.cmd](Play%20Lumenlife.cmd) at the repository root to run the staged build. The complete Windows package is in `Saved/Package/Windows`.

For a development build in a separate worktree, run `-Phase Compile` followed by `-Phase Package`. See [build, test and capture instructions](Notes/Build.md) for custom engine paths, benchmarks and cinematic capture.

<details>
<summary>Follow a tick through the source</summary>

| Layer | Where to look |
| --- | --- |
| Life | [`engine.c`](LumenCore/Core/engine.c) advances movement, feeding, social contact, births and deaths. |
| Social memory | [`social.h`](LumenCore/Core/social.h) keeps the four local traces. [`LumeSocial.h`](Source/ThirdParty/Lumen/LumeSocial.h) exposes the last decision and retained encounters to the observer. |
| Learning | [`brain.h`](LumenCore/Core/brain.h) reads the local scene, updates the recurrent actor and critic and samples controls. [`palm.h`](LumenCore/Core/palm.h) adds grip and adjusts movement. |
| Experiments | [`Inquiry.inc`](LumenCore/Inquiry.inc) supports the paired lesson replay. [`Lab.h`](Tests/Lab.h) selects alternative learning rules for the test programs. |
| Observation | [`History.inc`](LumenCore/History.inc) records events alongside simulation checkpoints. [`LumenCore.h`](Source/ThirdParty/Lumen/LumenCore.h) exposes the native interface. |
| Genealogy | [`LifeLedger.cpp`](Source/Lumenlife/LifeLedger.cpp) remembers each entry and death. [`LifeQuery.cpp`](Source/Lumenlife/LifeQuery.cpp) and [`PopulationSeries.h`](Source/Lumenlife/PopulationSeries.h) calculate relatives and counts through the chosen tick. |
| Time | [`LumeClock.cpp`](Source/Lumenlife/LumeClock.cpp) drives live time and replay. [`SiteMemory.cpp`](Source/Lumenlife/SiteMemory.cpp) keeps the first shelter available beyond the ordinary five-minute window. |
| Sound | [`SeaSound.cpp`](Source/Lumenlife/SeaSound.cpp) places the sounds of the animals and mixes the habitat. [`LumeScore.h`](Source/Lumenlife/LumeScore.h) chooses the next piece and the rest between performances. |
| Opening | [FirstTide.cpp](Source/Lumenlife/FirstTide.cpp) connects the orbital camera to the same swimmer you follow during play. [FirstMind.inl](Source/Lumenlife/FirstMind.inl) reads one decision and shows a selection of its connections. |
| Presentation | [`Landfall.cpp`](Source/Lumenlife/Landfall.cpp) controls the camera. [`LumeShoal.cpp`](Source/Lumenlife/LumeShoal.cpp) draws the creatures. [`LumeHabitat.cpp`](Source/Lumenlife/LumeHabitat.cpp) builds the coast. |

</details>

## Release history

<details>
<summary>From the first WebAssembly sea to A Taste for Light</summary>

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
| `v9.4` | The Cost of Thought | Compare siblings’ inherited tendencies and the decisions and lessons recorded in their lifetimes. |
| `v9.5` | A Light Between Us | Replay three turns with and without one neighbour’s light. |
| `v9.6` | The First Neighbours | Follow the history of a shelter site through changes of material and visitors. |
| `v9.7` | [Performance review](Notes/Performance97.md) | Measurements and tests for the 9.6 game. The Windows build and saved worlds stay at 9.6. |
| `v10.0` | [Within Reach](Notes/WorkingShore.md) | Follow a held reed and compare the fate of a single food light with and without a push. |
| `v10.1` | [The Weight of a Reed](Notes/BodyMechanics.md) | Inspect birth traits, growth and a change of posture under load. |
| `v10.2` | [A Second Try](Notes/Practice.md) | Follow repeated attempts and compare them with practice and teaching controls. |
| `v10.3` | [Where Food Gathers](Notes/Guide.md#where-food-gathers) | Follow drifting food after a reed changes hands or comes to rest. |
| `v10.4` | [The Short Crossing](Notes/Guide.md#the-short-crossing) | Compare travel, footing, wear and shade across the same channel. |
| `v10.5` | [What Survives](Notes/Guide.md#what-survives) | Trace a release at death, a later rejoin and an empty shelter. |
| `v10.6` | [Cities of the Tide](Notes/Guide.md#journeys) | Follow a traveller between two locations and see who came back. |
| `v10.7` | [The Long Shore](Notes/Review107.md) | Compare four modes, revisit the recorded shore and check a two-hour save. The Windows build stays at 10.6. |
| `v11.0` | [The Living Blueprint](Notes/Guide.md#the-living-blueprint) | Watch three generations grip reeds, try a parent's reach and follow an inherited change through a gain and a loss. |
| `v11.1` | [Happy Accidents](Notes/Guide.md#happy-accidents) | Trace a projected split and loss through ten births and compare four ways to hold one reed. |
| `v11.2` | [A Taste for Light](Notes/Guide.md#a-taste-for-light) | Watch inherited digestion in Two Lights, then compare a grain and a fleck on copies of the same meal. |
| `v12.0` | [A Face in the Shoal](Notes/Guide.md#a-face-in-the-shoal) | Roam the bay, recognise a familiar swimmer and revisit the last few seconds. |
| `v12.1` | [When the Hand Opens](Notes/Guide.md#when-the-hand-opens) | Follow a frond after release or press 8 to advance a live sea. |
| `v12.2` | [A Ripple in the Light](Notes/Guide.md#a-ripple-in-the-light) | Watch movement, light and contact unfold on the water and beneath overlapping leaves. |
| `v12.3` | [A Bend in the Shore](Notes/Guide.md#a-bend-in-the-shore) | Mark a place with 6 and press the period key to compare it later. |
| `v12.4` | [Look Closer](Notes/Guide.md#look-closer) | Use Look closer to move between a visitor, the frond it used and its family. |
| `v12.5` | [My Field Guide](Notes/Guide.md#my-field-guide) | Open the Field Guide with 0 to keep a dated observation, question or photograph. |
| `v12.6` | [A Life in Moments](Notes/Guide.md#a-life-in-moments) | Turn a page into a silent sequence of photographs and dated cards, then export a local picture story. |
| `v12.7` | [The Patient Camera](Notes/Guide.md#the-patient-camera) | Let the camera watch one subject, take over by moving, or play back a page you kept. |
| `v12.8` | [A Habit of Its Own?](Notes/Guide.md#a-habit-of-its-own) | Compare seven recorded turns with controlled copies and see why the learning question remains open. |
| `v12.9` | [The Long Return](Notes/Guide.md#the-long-return) | Keep a question from a live sea, revisit the evidence after a long jump and share a picture story. |

</details>
