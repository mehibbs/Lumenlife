# How soon can a Lume revise a memory?

**Keep the 9.0 learner.** A short record of recent gifts, losses and shared meals helped after two familiar animals changed behaviour. In the first 32 decisions after new evidence, accuracy rose from **50.19% to 52.13%**. The paired gain was **1.94 percentage points [1.42, 2.50]**, short of the three-point threshold. Gains grew with practice. They almost disappeared when the memories faded for another minute.

These are development results on the same 64 controller seeds (65001–65064) and 48 sea seeds (71001–71048) used in earlier work. No new confirmation sample was used. Only an isolated controller test received the extra inputs. Ordinary wild seas remain the default and Second Nature retains its existing rules.

## What the animal had to learn

In [Recognition](Recognition.md) one neighbour had given gifts and another had shared meals. The older affinity score was +1 for both. The reward for turning one way suddenly became a penalty, with no change in either history. We kept that test and added a separate one in which **the neighbours change what they do**. The relation between a type of experience and a rewarded turn stays fixed throughout this new test.

The [test](../Tests/Adaptation/Task.c) builds each history from the same founder in a clearing. Every six seconds one neighbour gives a gift and the other shares a pearl. The native transfer and feeding routines credit the subject exactly 7.5 energy either way. After eight such occasions the former giver shares pearls and the former meal partner gives gifts. After eight more they resume their original behaviour. Each exposure includes one nearest sighting. The two records have equal exposure throughout.

These are controlled sensory sequences. Each peer's history is built separately, with the subject's available capacity reset for each receipt. The 32 older sensations come from the original matched snapshots, including equal affinity. The exposure generator's energy changes never reach the training reward. Only the directional histories vary between the two familiar probes. No identity, correct turn, switch flag or future event enters the network.

### One additional timescale

The same three personal outcomes feed a second set of traces. Each adds the actual amount divided by ten, capped at one. Each second the new values retain 80% of their strength, a half-life of about 3.1 seconds. The existing values retain 98%, a half-life of about 34 seconds. Familiarity always uses the existing timescale. Mixed gifts and losses are checked separately. The choice task uses gifts and meals.

| Reading | Outcome inputs to the actor and critic | First 32 after change |
| --- | --- | ---: |
| Slow | Existing traces | 50.19% |
| Short | Only the faster traces | 52.25% |
| Both | Existing and faster traces | 52.13% |
| Duplicate | Two sets of the existing traces | 50.21% |
| Shuffled | Existing traces and faster traces rebuilt from reordered past receipts | 49.33% |

Three extra columns add 15 adjustable weights, all initially zero. Unused columns receive zero. The [runner](../Tests/Adaptation/Run.ps1) expands the readout in a scratch copy. The recurrent network, update rules, exploration and number of draws stay the same. The normalisation in the learner still depends on input magnitude, so duplicating an input can matter. The shuffled control permutes only the receipts already observed for that peer at each new exposure, preserving their amounts, count and time slots. It uses a deterministic hash outside the simulation stream.

### Measuring a changed choice

The primary comparison uses opposite rewarded turns at every trial. We reverse the mapping across sessions and mirror the scene. Each of three phases lasts 128 choices, with 16 choices per exposure. The first changed receipt precedes the first scored choice of phase two. The subject keeps its learned weights and recurrent state throughout. As in Recognition, one scheduled choice earns +11 or −11 on the next update.

At every trial both familiar histories are tested from the same incoming body, memory, reward and exploration draws. Their average accuracy measures discrimination. Every probe is undone before training. The scheduled action must match its probe. A separate test presents a stranger with no history or affinity against the scheduled target. Another applies 60 more seconds of fading to the traces and affinity while holding the rest of the state fixed. That delay isolates forgetting and omits any intervening learning.

| Matched choices | Slow | Both | Paired change in points and 95% interval |
| --- | ---: | ---: | ---: |
| Initial, first 32 | 51.54% | 52.17% | +0.63 [0.43, 0.85] |
| Initial, last 32 | 56.05% | 58.08% | +2.03 [1.17, 2.90] |
| Changed, first 32 | 50.19% | 52.13% | +1.94 [1.42, 2.50] |
| Changed, last 32 | 52.37% | 56.05% | +3.68 [2.67, 4.75] |
| Restored, first 32 | 50.57% | 52.89% | +2.33 [1.66, 3.04] |
| Restored, last 32 | 53.00% | 57.23% | +4.24 [3.00, 5.56] |

The pilot required a gain of at least three points in the first changed block with a positive paired lower bound. The lower bounds for the final initial and restored blocks had to clear −2 points. Both preservation checks passed. A larger gain late in the changed phase cannot replace the early test.

In that first changed block 46 controllers improved, 12 tied and six did worse. Controller 65022 fell from 50.78% to 50.00% on the paired probes and from 56.25% to 51.56% on the actual choices. Across all 64 controllers the actual choice gain was +1.73 points [0.85, 2.71]. Both traces outperformed duplication by 1.92 points and shuffling by 2.80. Short alone was competitive immediately after the change but reached just 52.80% at the end of initial learning.

**Before evidence.** A single probe at the first switch, before any changed receipt, scored 42.38% with both traces against the new targets. The same pre-switch observations scored 57.62% if the neighbours stayed as they were. On the original fixed histories, reversing only the payoffs gave 46.59% with slow traces and 46.55% with both over the first 32 choices.

**After a gap.** With 60 additional fades the first changed block scored 49.98% with slow traces and 50.15% with both, a gain of 0.16 points [0.02, 0.31]. With both traces and no extra delay, swapping the two histories scored 47.87% and the stranger scored 49.17%. The swapped score is the complement of the matched score by construction.

**Changing just one animal.** When only the giver changed, both traces scored 68.58% against 68.79% for slow alone. When only the meal partner changed, the comparison was 64.14% against 61.60%. Both peers now rewarded the same turn. Even the stranger scored 63.32% and 58.15% with both traces. A general turn preference can solve much of those tests. With neither behaviour changed the corresponding scores were 59.13% with both and 56.82% with slow traces.

[All blocks and controls](Data/9.1/Adaptation/Controllers.csv) · [Paired differences](Data/9.1/Adaptation/Differences.csv) · [Individual controller results](Data/9.1/Adaptation/Seeds.csv)

## What changed when free-living animals met again?

The [field experiment](../Tests/Adaptation/Field.c) tests **existing Second Nature memory** in the first half hour of each sea. No candidate worlds were run. A gift, drain or shared pearl had to precede separation by more than 300 units at a half-second sample. This exceeds the maximum visual range of 297. At least ten seconds after the latest exchange, the peer had to be the focal animal's nearest visible neighbour at 40–100 units. We took the first such decision per ordered pair. Both directions can qualify and windows can overlap.

The focal animal needed to retain that contact and a contact with a different individual. We chose the other record closest in familiarity, breaking ties by a deterministic hash. The alternative need not be nearby or alive. Unlike the earlier one-decision substitution, **two records exchange their gift, loss and meal traces once**, immediately before the focal reads its partner's memory. Both then update normally. Keys, sighting histories, actual receipt totals and the earlier affinity score stay in place. Identity, kinship, hunger, exposure, distance, location, incoming network state and random stream are identical at the intervention.

Each path starts from the preceding tick and runs for 96 ticks including the decision, even at the survey boundary. The intact path must match the entire observed context on the decision tick. Later draws, learning, memory eviction and interactions can diverge. Every observed sea matched an unobserved twin byte for byte at 30 minutes, and all three hashes and population counts matched the [9.0 survey](Data/9.0/Field/Field.csv). Sea 71009's second era is included.

| Excluding direct parent and offspring pairs | 71001–71024 | 71025–71048 |
| --- | ---: | ---: |
| Eligible returns | 8,116 | 7,908 |
| Latest contact retained | 5,997 | 5,821 |
| Second contact record available | 5,693 | 5,491 |
| Turn sign or exchange category changed | 35 | 37 |
| Gift occurred on only one path | 6 | 4 |
| Focal drained peer on only one path | 14 | 16 |
| Pair shared a meal on only one path | 4 | 4 |
| Focal survived on only one path | 1 | 0 |

The intact and swapped paths produced gifts to the peer in 391 and 391 windows in the first sample, then 306 and 308. A gift costs the giver at least one unit of energy. Averaging within each sea, the intact-minus-swapped gift rate was +0.005 points [−0.054, +0.066] and −0.022 [−0.097, +0.036]. The focal drained the peer less often with intact histories in the second sample, −0.172 points [−0.348, −0.018]. The first estimate was −0.067 [−0.179, +0.040]. Average remaining energy changed by −0.007 and +0.005 units. Initial motion along the bearing to the peer changed by less than 0.001 units on average in each group. The swaps show that an individual memory can matter. They leave a reliable benefit from selective partnerships unproven.

There were only **53 and 37** tested returns in which the last two exchange ticks switched between a gift received and a shared meal, counting only those two distinct incoming types. One motor category changed in the second group and none in the first. A gift followed by a drain loss or the reverse occurred in 42 and 44 tested returns. Such sequences may reflect opportunity. They offer little evidence about persistent changes in another animal's behaviour.

Separately, 985 and 941 direct parent–offspring returns had two retained contacts. In the 256 and 196 windows with an immature offspring, giving to this peer changed in zero windows in either direction. This sparse result cannot establish care or rule out effects elsewhere.

**A failed encounter.** In Sea 71001, #271 and #253 drained each other at tick 21,538. They were beyond 300 units at tick 21,704. At tick 21,932 #271 sensed #253 about 76 units away. Swapping outcomes with the record of #235 changed the exchange motor from +0.312 to +0.295. Both exceeded the +0.28 threshold. Only on the swapped path did they share a pearl, absorbing 12.28 and 12.43. This is the same encounter as the [earlier example](Recognition.md) with a different intervention. The selected example illustrates why motor categories and actual transfers need separate counts.

### Empty meeting places

The [place comparison](../Tests/Adaptation/Places.h) follows the ordinary paths without a swap. At a half-second sample when the partners are over 300 units apart and the focal is over 300 from the last exchange site, reflect the site across the focal's heading. The comparison point must be in bounds, over 80 units from the site, in the same land or water class and within 12 height units. Both 40-unit disks must be empty. The comparison disk must have no recorded exchange in this era.

We used the first qualifying match per focal with 30 seconds left to observe. A visit requires the focal inside the disk with nobody else in it, and the former peer dead or over 300 units from the focal. We retain deaths and failures to return. The former site and comparison disk received visits in 119 and 142 of 5,137 matches, then 108 and 136 of 4,987. The paired differences were −0.48 points [−1.14, +0.16] and −0.57 [−1.14, +0.06]. The disks can differ in food, shade and accessibility. Prior exchange is only a proxy for site use. Neither comparison establishes a search for a place or a partner.

[World checks](Data/9.1/Adaptation/Checks.csv) · [Per-sea results](Data/9.1/Adaptation/Seas.csv) · [Field estimates](Data/9.1/Adaptation/Field.csv) · [Place counts](Data/9.1/Adaptation/Places.csv) · [Paired examples](Data/9.1/Adaptation/Examples.csv)

## Reproduce and read the tables

Run from the repository root with PowerShell 7, MSVC x64, a Windows SDK and Node.js. The recorded tests used MSVC 14.44.35207, SDK 10.0.26100.0 and Node.js 24.24.0. All stepping is serial. Only generated copies under `Saved` are instrumented.

```powershell
./Tests/Social/Recognition.ps1 -Smoke -Check
./Tests/Adaptation/Run.ps1 -Smoke -Check
./Tests/Adaptation/Run.ps1 -Check
```

The second command repeats all controllers and Sea 71001. The third runs all 48 seas. Add `-Study Task` or `-Study Field` for one part, and `-ReportOnly` to reanalyse an existing run. Raw choices, scenes and locations are in `Saved/Adaptation` or `Saved/Adaptation-smoke`. The [analysis](../Tests/Adaptation/Report.cjs) checks every archived first and last block for the 64 slow fixed-cue controllers and the earlier 24 seas' return and retention counts.

* **Controllers** reports percentages. `cross` is the primary task. `through` ends a block of 32. `mean` is the paired-probe score. `trained` uses the scheduled decisions. `first` and `second` follow the original giver and meal partner. `before` is one pre-evidence probe pair per switch. Differences reports both traces minus the named control in percentage points. Seeds contains the first and last blocks of each primary phase.
* **Seas** sums observations by group, including unchanged swaps. `other` excludes direct parent–child pairs but may include other kin. `parent` and `child` identify the focal. `juvenile` overlaps both. `giftMeal` and `giftDrain` are subsets of `other`. Examples takes the first matching case per event and cohort, which can repeat a scene. The latest and preceding tick masks add 1 for giving, 2 receiving, 4 sharing, 8 taking and 16 losing.
* **Field** compares intact with swapped or former with comparison. `mean` is their difference. For `either` it is the rate of a turn sign or exchange category change, with cutoffs at ±0.28. Binary outcomes are percentages, differences are points, and `discordant` counts windows. `forward` measures the focal's displacement on the initial bearing over six ticks or to its last live sample. `closing` measures the largest reduction in distance while both live. `given`, `received`, `taken` and `lost` sum transfers before drain conversion. Food records each animal's actual pearl credit. Endpoint energy is zero after death.
* **Intervals** average mirrors and reward assignments within controller seed, or windows within sea, then weight contributing seeds equally. Resample those paired seeds with replacement 10,000 times, starting at 94151. Use sorted draws 250 and 9,750 from one. Empty subgroups supply no estimate. An all-zero bootstrap cannot bound a rare unobserved effect. Intervals are descriptive and unadjusted for multiple comparisons.
