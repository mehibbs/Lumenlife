# The Long Watch · Do Lumes learn to hunt?

[Play the encounters](Guide.md) · [Three-hour data](Data/7.1/Survey/) · [Day-long data](Data/7.1/Day/) · [Simulation rules](Tide.md)

**There is evidence of change across generations. There is little evidence that an adult gets better at hunting through its own weight updates.** Pursuits became more common even in the comparison worlds. Many ended with both animals taking energy. Families sometimes repeated a feeding pattern, but the stronger forms of specialisation lasted only a few generations.

Version 7.1 adds observation and replay. The neural controller, inheritance, contact mechanics and habitats are unchanged from 7.0. All the classifications below are measurements made after a run. No Lume sees them.

## What the game counts

A pursuit requires the same visible neighbour, a closing course for at least 18 ticks, more than 20 units of approach, forward motion and two observations of the neighbour moving away. A drain must follow. We count a **successful pursuit** when the pursuer actually absorbs energy. This definition misses failed attempts. It can include chance encounters and says nothing about intent, injury or whether the pursuer came out ahead.

The [rules for contact](../LumenCore/Core/engine.c) allow each Lume to drain the other on the same tick. Only one of those approaches may meet the [pursuit criteria](../LumenCore/Core/wild.h). The two transfers can differ. Transfer losses and the energy cap mean that the amount absorbed by one Lume can be smaller than the amount lost by the other.

**Watch the distinction in Sea 71044.** Open **Watch Tara and Eos.cmd** and press **F3**. This example was selected after looking through the survey. The game reconstructs the sea from its seed.

| Tick | Pursuer | Pursuer absorbed | Target | Target also absorbed |
| ---: | --- | ---: | --- | ---: |
| 40,641 | Tara #539 | 15.18 | Eos #556 | 16.05 |
| 40,749 | Eos #556 | 16.54 | Tara #539 | 15.47 |

The two approaches were 108 ticks or **6.75 seconds** apart. Tara, a generation 25 Lume, came from one of the rare three-generation runs of hunter-like behaviour. She was also pursued twice. Of the 351.22 energy she absorbed from food and drains, 190.35 came from drains and only 29.62 from pursuits. [Tara's four encounters](Data/7.1/Survey/Tara.csv) · [Family records](Data/7.1/Survey/Chains.csv)

## What changed in the sea?

We ran 48 pairs for three simulated hours each, then six fresh pairs for 24 hours each. That gives **108 field runs and 576 world-hours**. Each pair started with the same seed. In one world all Lumes learned as usual. In the other their neural weights stayed fixed during life, while memory, mutation, reproduction and selection continued. The table gives equal weight to each seed. A rate is the number of events per 1,000 simulated seconds of individual life, summed over all living Lumes. It accounts for differences in population size.

| Outcome | 3 h learning on | 3 h frozen | 24 h learning on | 24 h frozen |
| --- | ---: | ---: | ---: | ---: |
| All drains | 48.268 | 43.464 | 54.362 | 50.828 |
| Successful pursuits | 3.025 | 2.668 | 3.510 | 3.264 |
| Successful pursuits without a return drain that tick | 1.226 | 1.431 | 1.275 | 1.521 |
| Successful pursuits as a share of all drains | 6.26% | 6.09% | 6.46% | 6.42% |

In the three-hour survey, the learning worlds had **13.4% more successful pursuits**. The difference was +0.357 per 1,000 Lume-seconds, with a paired 95% interval of +0.163 to +0.552. It was positive in 33 of 48 pairs. Drains in general also increased. The difference in the pursuit share was just +0.17 percentage points, with an interval from −0.05 to +0.40 points.

In the first half-hour the pursuit rates were 2.05 and 1.76. In the last half-hour they were 3.51 and 3.04. Both rose. The extra increase in the learning worlds was +0.18, with an interval from −0.20 to +0.54. [Half-hour windows](Data/7.1/Survey/Windows.csv) · [Paired differences](Data/7.1/Survey/Intervals.csv) · [24-hour results](Data/7.1/Day/Intervals.csv)

### Who took energy back?

![Two-way encounters explain the higher total. The one-way portion is shorter in the worlds with learning.](Images/Lumenlife-71-Contact.png)

After watching Tara, we checked the reverse transfer in every recorded pursuit. In the ordinary three-hour worlds **36,812 of 62,192 successful pursuits** had a return drain by that same target on the same tick (59.2%). In the frozen worlds the proportion was 45.9%. These are pooled event counts. A later reply or a drain by a third animal does not count as a return.

For one-way encounters alone, the rate was **lower** with learning, by 0.206 per 1,000 Lume-seconds (95% interval −0.321 to −0.090). All six day-long pairs showed the same direction. This exploratory check explains why more recorded pursuits can coexist with little evidence of better hunting. It cannot tell whether a Lume recovered the energy spent on the chase. The in-game bars round each rate separately. [Three-hour exchanges](Data/7.1/Survey/Encounters.csv) · [Day-long exchanges](Data/7.1/Day/Encounters.csv)

## Did the same adult improve?

![The study compares pursuit rates across six half-hour windows and shows the paired moving-target result.](Images/Lumenlife-71-Study.png)

The first comparison above changes learning for everyone. Over time the bodies, neighbours, resources and family trees also change. To isolate the effect of an adult's own weights, we ran two further comparisons.

| Paired comparison in ordinary three-hour worlds | Current weights | Birth weights | Difference in percentage points, 95% interval |
| --- | ---: | ---: | ---: |
| Successful pursuit on a moving course | 18.77% | 19.05% | −0.278 [−0.529, −0.028] |
| Same course, adults with a previous pursuit | 19.83% | 20.00% | −0.176 [−0.638, +0.270] |
| Any successful pursuit in the next six seconds of a natural scene | 1.181% | 1.175% | +0.006 [−0.108, +0.120] |
| Pursuit of the initially nearest target in that scene | 0.539% | 0.487% | +0.052 [−0.012, +0.115] |

**Open-water course.** Every five minutes the test sampled up to four living Lumes aged at least 60 seconds. Each sample ran 16 paired moving trials with mirrored starting angles, two speeds, identical bodies, fresh memory, energy set to 60 and matched exploration draws. The neighbour started 72 units ahead, moved forward at 12 or 20 units per second and sideways at 4. Each trial ended on the first exchange or after six seconds. The focal Lume used the game’s senses, movement, contact and pursuit detector. Both copies kept their weights fixed during the trial. Another 16 stationary trials per sample checked contact and draining. No stationary trial produced a pursuit. In the frozen worlds the two policies agreed in every pursuit trial.

The main survey produced 6,897 adult observations, including 2,052 with a previous pursuit, and **110,352 paired moving trials**. A Lume can be sampled more than once. Current weights did slightly worse on this course. Contact also declined and the moving-versus-still drain comparison showed no clear change specific to motion. The six day-long runs gave 20.04% versus 20.30% across another 110,592 paired trials. [Trial totals](Data/7.1/Survey/Probes.csv) · [Previous experience](Data/7.1/Survey/Experience.csv)

**Natural scenes.** In a follow-up, every ten seconds we sampled at most one ready adult with no ongoing pursuit track. Its nearest visible neighbour had to be 50 to 132 units away, unguarded and past newborn protection. Two copies of the entire scene retained current memory, position, previous movement and surroundings. One restored just the focal animal's recurrent, motor and hand weights to birth values. Weight updates stopped on both copies for six seconds. Movement and other animals could respond differently as the paths diverged.

Across **50,342 opportunities**, the current copy succeeded 594 times and the birth copy 591 times. Only the current copy succeeded in 397 cases and only the birth copy in 394. The named target was caught 271 versus 245 times. The replay matched both hashes at all 288 half-hour checkpoints. [Natural scene counts](Data/7.1/Survey/Forks.csv)

**What did improve?** On the moving course, the birth weights of adults sampled in the final half-hour scored 22.87%, up from 16.49% in the first half-hour. The difference was +6.38 points [3.47, 9.24]. Those were different animals. Inheritance, body changes and which animals survived to be sampled can all contribute. Neither test isolates how much came from each mechanism. A small average effect also leaves room for individual differences and behaviours outside these tasks.

## Did separate populations emerge?

The main criteria use completed lives lasting at least one minute with 30 or more energy absorbed from food, remains and drains combined. Gifts are excluded. This avoids calling an early death or a still-living youngster a specialist.

- A **hunter-like** life included at least two successful pursuits and at least half its intake from all drains.
- A **prey-like** life was on the receiving end of at least two pursuits, made none and got at most 10% of its intake from drains.
- A **family streak** follows consecutive parent-to-child links with the same classification. A new founding population starts a new ancestry. Adult overlap begins 60 seconds after birth and ends at death. The labels use the whole life retrospectively.

| Ordinary worlds | 48 × 3 hours | 6 × 24 hours |
| --- | ---: | ---: |
| Highest generation reached per world | 89–112 | 722–754 |
| Eligible completed lives | 107,182 | 108,797 |
| Hunter-like / prey-like | 783 / 1,520 | 1,197 / 782 |
| Hunter-like Lumes also pursued | 384 | 590 |
| Made and received pursuits across all eligible lives | 17,959 | 23,193 |
| Three-generation endpoints, hunter-like / prey-like | 3 / 6 | 3 / 3 |
| Longest streak in either role | 3 | 3 |
| Worlds with three adults of each role simultaneously | 0 | 0 |
| Worlds with third-generation adults of both roles simultaneously | 0 | 0 |

There was some family resemblance. In the three-hour worlds there were 30 hunter-like parent-child matches versus about 11 expected and 90 prey-like matches versus about 60 expected. The reference holds each qualifying parent and its number of eligible children fixed, then uses the role frequency among eligible children in the same seed, founding population and generation. Shared habitat, related bodies and common exposure can all contribute. Only 33 of 1,887 pursuits by hunter-like individuals targeted prey-like individuals. The target count includes animals outside the eligible sample, so this is descriptive and does not measure preference.

**Mixed diets became common.** In generations 1–25 of the main survey, 13,543 of 24,609 eligible lives got 10% to less than half of their intake from drains (55%). In generations 76–100 it was 18,138 of 23,038 (79%). Mean fang and armour traits rose together across those bands, from 0.44 and 0.50 to 0.64 and 0.77, averaging each sea equally. In the day-long worlds 88,284 of 108,797 eligible lives (81%) fell into that middle band. These data fit a population with many mixed strategies. [Generations](Data/7.1/Survey/Generations.csv) · [Day-long generations](Data/7.1/Day/Generations.csv)

**The conclusion depends on the definition.** A broader screen required just one pursuit and 35% drain intake for hunters, or one pursuit received, none made and at most 20% drain intake for prey. Then 46 of 48 survey worlds and all six longer worlds had three adults of each kind overlap at some point. Hunter-like streaks reached 10 generations in the survey and 12 in the day-long runs. Requiring half of intake to come from actual pursuits alone left just two qualifying hunters in each study. Temporary feeding differences are much easier to find than two persistent, distinct populations.

[Survey role counts](Data/7.1/Survey/Roles.csv) · [Day-long role counts](Data/7.1/Day/Roles.csv) · [Day-long family records](Data/7.1/Day/Chains.csv)

## Repeat the experiment

Use PowerShell 7, Node.js, MSVC and a Windows SDK as described in [Build](Build.md). The tests run headlessly without Unreal.

```powershell
./Scripts/Hunt.ps1 -CheckOnly
./Scripts/Hunt.ps1
./Scripts/Hunt.ps1 -Fork
./Scripts/Hunt.ps1 -Tag Day -First 72001 -Count 6 -Minutes 1440 -Workers 6
```

For a short replay use `./Scripts/Hunt.ps1 -Tag Example -First 71044 -Count 1 -Minutes 60`. Add `-Fork` on a second run with the same arguments to include natural scenes. Use a different tag for a different sample. Full raw records stay under `Saved/Hunt/<tag>`. The generated survey header can be compared with [the in-game results](../Source/Lumenlife/HuntResults.h).

- [Field study](../Tests/Hunt.c) uses strict floating point and the existing lab switch. Seeds 71001–71048 and 72001–72006 each ran once normally and once with weight updates and imitation writes disabled. Recurrent memory, exploration, mutation, selection and reproduction continued. We retained all epochs including four reseeds in the ordinary three-hour sample. None of the six ordinary day-long worlds reseeded.
- [Natural scene test](../Tests/HuntFork.c) runs separately on the 48 ordinary trajectories. The replay and short trials are excluded from the 576 world-hours.
- [Analysis](../Tests/Hunt.cjs) checks population, ancestry, intake and event counts. It resamples whole paired seeds with replacement 10,000 times for percentile intervals. Seed means give every sea equal weight. Each interval describes one contrast and has no multiple-comparison correction. The day-long sample contains only six pairs. The contact breakdown, experience subgroup and natural scenes are exploratory follow-ups.
- `Field.csv` holds cumulative half-hour checkpoints. `Windows.csv` describes each half-hour separately. `Probes.csv` and `Forks.csv` give counts in that interval. `Cohorts.csv` groups lives by half-hour of birth and stores sums for traits and diet shares. `Generations.csv` gives means for those traits and shares within 25-generation bands. Late bands can be incomplete. `Roles.csv` reports the longest simultaneous occupancy in seconds per world for one pair, three of each role and one third-generation adult of each role. `Intervals.csv` reports the paired estimates. In all tables with a frozen column, 0 means ordinary and 1 means weight updates disabled.
