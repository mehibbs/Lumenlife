# A closer look at Lumenlife

[Start playing](../README.md) · [Inside a Lume](#inside-a-lume) · [Research](#research) · [Highlights](#highlights) · [Watch a world](#watch-a-world)

## Inside a Lume

A **C simulation** runs the sea at 16 ticks per second. **Unreal Engine 5** takes you from orbit to the waterline and draws the signals passing through the animal you’re following. The camera reads the simulation without using any of its random numbers. Run the same seed and rules without graphics and you can reproduce a turn you saw on screen.

![A swimming Lume surrounded by the inputs, ten memory cells and four outputs of its own neural network.](Images/Lumenlife-83-Brin.png)

*Press **Space** during the opening to [freeze a real decision](Guide.md#watch-a-decision). The lights on the left show what came in. The four on the right show what the Lume did.*

Every **375 milliseconds**, each Lume makes a new choice.

1. **Sense and remember.** A recurrent neural network combines 32 inputs with ten memory cells. A food light straight ahead can provoke different turns depending on what happened on the way there.
2. **Act.** The network controls turning, speed, energy exchange and light. Near a frond, a second controller handles grip and adjusts the animal’s movement.
3. **Learn.** One part of the network predicts future reward. A meal, a costly chase or a cheaper walk through shade can upset that prediction. The difference changes the weights behind recent decisions.

A young Lume can also **copy an adult**. At birth it inherits a mutated version of its parent’s starting network plus part of what the parent learned. Its own memories start empty. Bodies evolve too. Heavier armour protects a Lume from losing energy on contact, but slows it down.

There’s no command for “hunt” or “build”. A Lume can pull a frond across the shore. If another animal walks in its shade, the walk costs less energy. The game recognises shared shelters, but gives no bonus for building one. **Can a behaviour like that spread through a population?**

In the optional [Body study](BodyMechanics.md), each family can pass down a different division of strength among two to four pairs of limbs. A pair occupied with gripping can’t paddle at the same time. You can watch a Lume shift its weight, then compare its children at the same age. An upright moment under load is a change in posture. Finding out whether an inherited shape helped a family survive takes many more observations.

<details>
<summary>Explore the network, reinforcement learning and inheritance</summary>

![The recurrent layer has 420 weights, the actor and critic have 210 between them and the hand adds 66.](Images/controller.svg)

An ordinary Lume has **696 adjustable weights**. In the optional **Second Nature** mode a Lume keeps fading records of up to five neighbours. Past sightings, gifts received, energy lost and shared meals with the nearest visible neighbour feed directly into the four motor outputs and the reward predictor. That adds 20 weights, bringing the total to **716**.

![How movement, energy costs and prediction error feed back into the next decision.](Images/learning.svg)

The actor chooses a movement with some random exploration. The critic estimates future reward. A fading record called an *eligibility trace* lets feedback reach several decisions back. The learner can therefore adjust a turn even if the meal comes later.

At birth, the child receives 52% of the parent’s lifetime changes to recurrent weights, 68% for motor outputs and 60% for the hand, subject to damping and limits. The critic and learning traces reset. The [implementation notes](Research.md#how-a-decision-changes-the-network) walk through one update.

Press **F12** during play to [experiment with a decision](Learn.md). Silence one connection or clear a memory, predict the result and press **Space** to check. **Esc** returns to your sea.

</details>

## Research

### What did the reeds change?

| Observation | What the comparison showed |
| --- | --- |
| [A held reed moved food](ReedOutcomes.md) | In 106,215 moves, the holder gained immediate reach 241 times and lost it 6,961 times. A particular meal can depend on a push even when the wider feeding benefit is uncertain. |
| [A Lume tried again](Attempts.md) | Suki’s long sweep ended in a meal. The [practice comparisons](Practice.md) did not establish a learning or teaching advantage. |
| [A shelter grew](Service.md) | A guest saved energy under a rejoined piece. The earlier break left other cover in place, so we couldn’t establish that the work restored a lost service. |
| [Animals travelled between sites](Routes.md) | The four replayed seas contained 45 journeys. Two travellers carried a reed throughout. Two others took shade at both ends with each exposure entirely inside the relevant visit. |

The longer question is whether tool use, construction and eventually cities can emerge from ordinary decisions. The [six pairs of sites](Districts.md) all lacked a second verified function. [Interrupting shade at one site](Settlement106.md) did not establish that another depended on it. The game shows the paths and leaves the question open.

### Two earlier field studies

**2,156 world simulations · 1,600 simulated hours · 1,167,181 births**

Two field studies alone cover **66 days and 16 hours** of simulated life across **1,078 pairs** of seas. Each pair began with the same animals and terrain. We changed one rule, then let both populations live with the consequences.

| Field study | What changed between the two seas? | Runs | Simulated hours | Births |
| --- | --- | ---: | ---: | ---: |
| [The Long Watch](LongWatch.md) | Could the animals change their neural weights during life? | 108 | 576 | 475,424 |
| [Second Nature](Data/9.0/Field/README.md) | Could they remember different kinds of encounters with each neighbour? | 2,048 | 1,024 | 691,757 |

One of the day-long seas reached **generation 758**. The half-hour Second Nature comparison recorded **329,552,514 individual decisions** across both sets of rules.

<details>
<summary>Check the totals against the raw records</summary>

The Long Watch ran [48 pairs for three hours](Data/7.1/Survey/Field.csv) and [six pairs for 24 hours](Data/7.1/Day/Field.csv). Second Nature ran [1,024 new pairs for half an hour](Data/9.0/Field/Confirmation/Field.csv). Each pair contributes two runs. The hours measure time inside the seas.

Each file contains cumulative checkpoints. Take only the last row for each seed and rule setting, then sum `births` and, in the Second Nature file, `decisions`. The final ticks are 172,800, 1,382,400 and 28,800 respectively. The totals exclude development runs, repeat analyses and short replays.

</details>

### How do you tell learning from luck?

If a population gets better at finding food, perhaps the best foragers simply had more children. To see what an individual learned, we can put the **same animal back in the same situation** and change one thing about its past.

| Question | Experiment |
| --- | --- |
| Can a Lume learn when the reward comes late? | [8,192 experiments](Research.md#can-we-show-learning-on-a-controlled-task) tested one network at a time. Together they covered **2,031,616 decisions** with memory gaps, delayed rewards and changing rules. |
| Does an adult pursue prey better than it could at birth? | [220,944 paired trials](LongWatch.md) tested adults on a moving course. [50,342 pairs of six-second replays](Data/7.1/Survey/Forks.csv) kept their actual neighbours and memories intact. |
| Does practice make a better builder? | [343 shelter runs](Study5.md) varied grip, learning, imitation, inheritance and shade across seven conditions. |
| Can a neighbour’s light change a turn? | In [11,429 decisions](Transmission.md) we hid one sender’s pulse from one receiver and replayed the turn. |

These experiments count separately. Many revisit a moment in an existing sea.

<details>
<summary>See the results, including experiments that changed our minds</summary>

**Delayed rewards.** With two unrelated decisions between a turn and its reward, the learner chose correctly **68.8%** of the time. A network with fixed weights scored **50%**. When we let earlier decisions keep their influence for longer, performance improved at a delay of eight decisions and got worse at two.

![Longer traces raised accuracy from 54.0% to 57.5% at a delay of eight decisions, but lowered it from 68.8% to 65.6% at two.](Images/credit.svg)

Across 32 matched seeds the longer trace helped when a rich food patch suddenly moved. In ordinary seas the animals ate less per second of life and had fewer offspring. [We kept the original learner.](Research.md#which-changes-earned-a-place-in-the-game)

**Social memory.** In a [controlled test](Recognition.md) Lumes learned to distinguish a neighbour who gave them energy from one who shared meals. In the field, 872 ordinary seas and 848 Second Nature seas reached a shared shelter by minute 12. By minute 30, **1,023 of 1,024** in each group had one. We couldn’t rule out a delay large enough to matter [early in the run](ShelterTiming.md), so Second Nature remains optional.

**Forecasts.** In 13 similar situations, a Lume had made contact with a neighbour every time. On the next pass the model predicted another encounter and got it wrong. Overall, a simple distance check beat the predictor. [Try the forecast before revealing the outcome.](Forecasts.md)

**How fast can a busy sea run?** At 10×, the live clock kept up with 160 simulation ticks per second in four short tests. In the busy Second Nature test at 10×, advancing the sea took 0.76 ms of a 15.02 ms game-thread frame. The [performance review](Performance97.md) shows where the time went and why we kept the existing renderer.

The research archive also covers [how quickly memories change](Adaptation.md), [finding the way back](Landmarks.md), [what siblings inherit](Cognition.md) and [earlier studies of social behaviour](EarlierStudies.md).

</details>

## Highlights

### One lesson, two paths

**Hal took energy from Zora. Less than a fifth of a second later, she copied the very movement he’d just used.**

What did she get out of it? We went back to the instant before the lesson and ran the sea twice. Both Zoras saw Hal and chose to copy him. Only one kept the change to her network.

The lesson nudged her first turn from **+0.3408** to **+0.3245**. Twelve seconds later, the Zora who copied Hal had eaten **three meals**. The other had eaten **two**.

![Zora’s two routes diverge. After twelve seconds she has collected 45 food energy with the lesson and 30 without. Both paths reach 90 by one minute.](Images/zora.svg)

After a minute both had eaten six meals, and the Zora who copied Hal had **less energy left**. By then a birth had changed the order of random events in the two seas. We can trace the first turn directly to the lesson. A minute later we’re watching two different histories unfold.

**Replay it.** Open **Watch Zora.cmd** and press **X**. Compare twelve seconds with **3**, a minute with **4** and the 3D replay with **V**. [Trace the turn through the code](Research.md#one-turn-from-input-to-motion) or [inspect both paths](Data/6.0/Paths.csv).

### The chase that went both ways

Tara chased down Eos and took **15.18 energy**. In the very same tick Eos took **16.05** from Tara. Just **6.75 seconds later**, Eos was chasing Tara. Again, both took energy.

![Tara catches Eos underwater. The replay records energy flowing in both directions at contact.](Images/Lumenlife-71-Tara.png)

That exchange made us look again at what we called a successful hunt. In the three-hour seas with learning enabled, **59.2% of successful pursuits** ended with the target taking energy back on the same tick.

Across the same survey, seas with learning recorded **13.4% more successful pursuits** per hour of Lume life than seas with learning frozen. Did individual adults become better hunters? We replayed 50,342 scenes with each adult’s current network and again with its birth weights. In **397** scenes only the experienced version succeeded. In **394** only the birth version did. A difference of just three.

**Replay it.** Open **Watch Tara and Eos.cmd** and press **F3**. [See both transfers](Data/7.1/Survey/Tara.csv) or [read the hunting study](LongWatch.md).

### A shelter outlives its maker

Vika first visited the shelter as a guest. She walked in the shade of a frond that another Lume had moved. Later she dragged in a frond of her own, adjusted it and died.

**Three quarters of a second after Vika died, the shelter helped her child, Alea.**

![Vika grips a long, veined frond and pulls it across the shore.](Images/Lumenlife-5-Vika.png)

We replayed a single tick of Alea’s visit with the moved fronds in exactly the same positions and switched off their shade. Alea made the same movement, but it cost her more energy. We could measure what Vika left behind. Establishing that Lumes learn to build proved harder. In [48 matched pairs](Study5.md), 37 seas produced a shared shelter when Lumes could learn to adjust their grip and 35 did when we froze the grip weights.

**Find the shelter.** Save with **S**, then press **D** to start the classic Opal Deep film. Once the shelter forms, **U** replays it. [Follow Vika and Alea in the event log](Data/5.0/Encounter.csv) or [see how the shade test works](Study5.md).

### One flash reverses a turn

Nilo flashed. Esme turned. When we hid just Nilo’s pulse from Esme, **she turned the other way**. We tried again, this time letting a one-second-old pulse reach her. She turned in the original direction.

Across 96 seas, hiding one sender’s light reversed **375 turns**. It happened in every sea we tested. We could show that one Lume’s light changed another’s movement. We couldn’t show that seeing it reliably earned the receiver more food.

**Try it.** Press **F12**, then **7**. Pick one of three encounters and predict the turn before pressing **Space**. [Explore the light and teaching experiments](Transmission.md).

## Watch a world

[Play on Windows](../README.md#how-do-i-play) · [Player guide](Guide.md)

Press **8** during live play to advance by 10 minutes, an hour, six hours or continuously at **100×** or **300×**. The overview shows the actual speed. Save first if you want to return to the start of the jump. Read the [Windows review](Review129.md) for measured rates and busy-world limits.

Start in **Free roam**. Drag with the middle mouse button or use **Shift + arrows** to move across the sea. Choose **Look closer → Just now** to replay up to six seconds and **Return to my view** to pick up where you left off.

Ordinary wild is the default. The guided recordings run on separate copies. For earlier releases, see [worlds and saves](Guide.md#worlds-and-saves).

1. **Follow a life.** Click a swimmer or press **Tab** to select one. Press **5** to follow. Use **Space** to pause and **I** to compare how its inherited and current networks respond to the same scene.
2. **Catch what you missed.** Press **A** for recent encounters or **Z** for a lesson. In live play, the arrow keys **←** and **→** move through history in ten-second steps. **End** brings you back.
3. **Find the next generation.** Press **F5**, choose **Siblings** on a life card and compare the lessons each child has copied. **F6** shows how the whole population has changed.

![The family tree connects Willa with her parent Lyra, her sibling Theo and her three children.](Images/Lumenlife-81-Family.png)

*Ten minutes into this sea, only five of the 30 founding lines still have living members. One family accounts for 18 of the 38 survivors. Open **Explore Willa.cmd** to meet them.*

### A Taste for Light

![Bram just before the first grain, with the two food counts on the left and the family and decision panel on the right.](Images/Lumenlife-112-Bram.png)

Start **Meet Bram.cmd**. One tick from now, Bram will eat a grain. Press **Space** to watch. The inspection panel (**I**) shows what he keeps from grains and flecks. **Home → J** starts a new experimental Two Lights sea with a different seed.

In **Home → F**, follow one light from its arrival to a swimmer’s mouth. Press **M**, then **C**. These [recordings](MealRecord.md) use copies of earlier meals. **Tab** switches lights. The same digestive change gives Bram more from a grain and less from a fleck.

The sea seed assigns profiles to existing lights. There’s no extra food and feeding is automatic. The [48-sea study](MealField.md) found the trade-off in every sea. Population effects remain uncertain, including a possible loss of shared shade. Ordinary wild remains the default.

Two Lights can run less smoothly in some seas. The [Windows checks](Performance112.md) found slower frames in Sea 91638 at all four speeds. The simulation kept pace in every live 10× test.

### Happy Accidents

**Home → K** opens a family from Sea 71013. What if a tip copied itself at birth? The two tips share one spot at first. Press **Tab** to see them separate, then press it again to see which one survives. The dates and family are real. The extra tips are a projection.

Press **C** to try two grips from another sea. **Space** plays a turn. Switch hands with **1–4** at any step. Can both tips move a reed farther than one? Try **Tab** for a grip that comes loose. [The trials](TipTrials.md) found changes in rotation, and every successful split had a one-tip match. Live Lumes keep a single tip.

### The Living Blueprint

![Yael holds reed 157 on shore. The comparison shows the original hand inside the pickup radius and the neutral copy outside it.](Images/Lumenlife-110-Yael.png)

Fenn is nine ticks past maturity when the hand closes around reed 55. On the previous tick it closed on empty water. In **Home → U**, use **A** for the adult grip and **←** for that earlier attempt. Press **C** to try Kit’s reach. On the same turn, with the same reed, the copy reaches it. Press **→** to see Fenn catch it unaided a sixteenth of a second later.

**J** takes you to Fenn’s first juvenile grip. **B** shows Kit and Uma at the same date. **M** models all three at the same stage of growth. In a Working Shore sea, try **F5 → B → U** with a family of your own. [How the recording was checked](BlueprintField.md)

From the recorded family, press **I** for a separate experiment with inherited growth. Yael inherited a longer, narrower hand from Bria and passed the same growth instruction to Silva. Press **1** for the reed Yael caught and **2** for the one Silva missed. Removing the change on copies reversed both outcomes. This tests two grips. It leaves open whether the change helped the family survive.

**Home → E** starts an optional Endless Forms sea. Try **F5 → B → U** to inspect a family’s growth. In [48 paired seas](BlueprintField.md#what-happened-when-growth-was-inherited), inherited changes gained 2,385 grips and lost 2,747 on otherwise identical attempts. The study found no clear reproductive advantage for longer hands.

Some seeds become much busier under these rules. On the [test machine](Performance110.md), one sea with only three Lumes on Working Shore held about sixty in Endless Forms. Frame times rose at every speed in that sea.

### Cities of the Tide

![Grace’s path between two shade visits on the left and the same animal under frond 176 at tick 22,270 on the right.](Images/Lumenlife-106-Grace.png)

Open **F7 → J · Journeys**. **Tab** switches between your sea and the recorded example. In Sea 71014, press **Space** to watch Grace #312 leave one shelter and reach another. Grace found shade at both ends and went 50 ticks without any in between. Try **V** for a closer look.

From Grace, press **Page Up** once. Asa #280 carried reed #91 back the other way. Step through the arrival at 22,080 and the placement at 22,095. The new position [moved shade between the two sites](Footprint.md). **Esc** returns to the [original selection in Places](Guide.md#journeys).

### What Survives

Press **F7**, then **L**. Finn’s last reed joined a shelter on the tick he died. Step back once to see it in his grip. **Page Down** jumps to a visitor who was born later and took shade there. **Tab** opens the next [shelter history](Guide.md#what-survives).

### The Short Crossing

Choose **Home → H · Crossing study**. Watch Opal use two linked reeds, swim the gap and reach the far bank. Press **V** to follow the route from above. Press **C** to compare a copy with Opal’s footing assistance removed. The [five routes](Guide.md#the-short-crossing) include a retreat and a trip that costs more with support.

### Where Food Gathers

Choose **Home → G · Drift study**. A Lume let go of reed #136 more than twenty seconds ago. The current is still pushing food against it. Press **C** to see where that same light goes when it can slip past this reed. **Tab** follows another light to a [visitor’s meal](Guide.md#where-food-gathers).

### A Second Try

Choose **Home → V** and press **Tab** three times to [follow Suki in Sea 709](Guide.md#a-second-try). Use **Page Down** to go from an empty hand to a single push, then to a long sweep. Suki lets go and eats the light. Would Suki still have eaten [without the last push](Attempts.md#a-useful-failure)?

### The Weight of a Reed

![Pippa Bloom stands on one pair and holds a reed in the other beside the water in Sea 709.](Images/Lumenlife-101-Pippa.png)

Open **Meet Pippa.cmd** in the Windows package. Pippa is leaning back over one supporting pair, carrying a reed with the other. Press **Space** to see the posture change on release. **Meet Gale.cmd** opens a different carry in the same sea. Gale grips with the middle of three pairs and stays level.

Press **F5 → B** to [compare three generations](Guide.md#the-weight-of-a-reed). **M** lets you compare them at the same stage of growth. The [body experiment](BodyMechanics.md) stays separate under **Home → P**. In [48 paired seas](BodySelection.md) the animals earned 37% fewer shared shade credits than in Working Shore. Neither carry establishes that an upright gait evolved.

### Within Reach

![Tavi grips reed 51. A yellow dashed line and a solid mint line trace the reed and food light before and after a push in Sea 71028.](Images/Lumenlife-100-Tavi.png)

Open **Home → V** to watch Tavi pull a reed past a food light. Press **→** to step forward, then click the reed to see where it started. Tavi eats on the next tick. On a [matched copy](ReedOutcomes.md) without the final push, the same light stays uneaten for six seconds. **Tab** shows two more encounters, including a near miss.

**Home → W** starts a [Working Shore experiment](Guide.md#follow-a-reed). Reeds moved food out of their holders’ reach far more often than into it. [Across 48 seas](WorkingShore.md), the evidence for an overall feeding benefit remains inconclusive. Ordinary wild is still the default.

### The First Neighbours

What happens at a shelter after the last visitor leaves? Press **F7**, choose **Q** for shelters, select a visit and press **R**. [Place history](Continuity9.md) follows that spot through repairs, empty stretches and new arrivals, even after the original fronds are gone.

In one sea, Finn carried a frond for over three minutes. When he died his grip released and the frond joined a shelter. Later, its shade helped **a guest born after Finn died**. [Follow the repair and the later visit](Continuity9.md#the-guest-carrying-a-frond).

### Meet a familiar neighbour

Start **Second Nature** with **Home**, then **B**, or open **Start Second Nature.cmd**. Press **F10** to see whom your Lume remembers. Ordinary wild seas use the original rules.

For a guided example, open **Meet Otis.cmd** and select Bela. She has given Otis energy and taken several times as much from him. Press **H** to see their encounters, **R** to find returns after a separation and **V** to read the story from her side.

![Otis’s memory of Bela, including gifts, losses and the effect of recall on his last decision.](Images/Lumenlife-90-Otis.png)

[Follow the pair through time](FamiliarFaces.md) · [Explore the observer guide](Guide.md) · [Change display settings](Display.md)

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
| **F7** | Open [Places](Guide.md#places). Inside Places, **J** opens Journeys and **L** opens What Survives. |
| **F8** | Take a clean photograph, even during a replay. |
| **F** / **J** | Trace a family or visit a living parent or child. |
| **Y** / **G** | Find the first shore or open the world journal. |
| **X** then **B** | Follow a frond carrier and inspect its grip. |
| **T** / **D** | Restart the classic opening or the Civilisation film. Save first. |
| **Home** / **N** | Browse saved worlds or start a new wild sea. |
| **Esc** | Close a panel or open Settings during play. A resolution preview reverts after 15 seconds unless you confirm it. |

**S keeps a [permanent save](Guide.md#worlds-and-saves).** Wild play keeps four automatic saves per rule set in the [current world folder](Guide.md#worlds-and-saves). Save classic worlds before restarting or quitting. Use the build that made each earlier save.

[The inspector](Images/Lumenlife-4-Hal.png) · [The atlas](Images/Lumenlife-7-Atlas.png) · [The population](Images/Lumenlife-81-Population.png) · [All controls](Guide.md)

</details>

<details>
<summary>Listen to the crossing and the creatures</summary>

Open **Listen to the sea.cmd** in the Windows build. Sea 709 begins underwater. Small pockets of air rise around Brin. After a few seconds the opening of Debussy’s *The Sunken Cathedral* comes into focus. When the first animal reaches land, the full chords return with the wide view of the coast.

![The sound mix over Sea 709, with separate controls for music, creatures and weather.](Images/Lumenlife-82-Mix.png)

Press **F9** to adjust the mix. With the mix open during live play, press **Enter** to hear another piece. The music has its own clock, so you can speed up a sea without speeding up the performance. The sound of the animal follows the picture even in a slow replay.

- **Listen for Mara.** Open **Explore the Tide.cmd**, find the birth in the highlights and listen for a soft intake and a second wet release. A single tick contains the meal and the birth.
- **Hear both sides.** Open **Watch Tara and Eos.cmd** and press **F3**. A pursuit and a return drain can land on the same tick. Listen for the sharp contact against the rush from the other side.

[Sound controls](Guide.md#audio) · [Performances and historical scores](../Tools/Audio/Score.md) · [Creature and habitat sounds](../Tools/Audio/LifeSounds.md)

</details>

[Observer guide](Guide.md) · [Wild shore rules and survey](Tide.md) · [Build and verification](Build.md)
