# A moment ahead

**Can a Lume's recent experience tell us what will happen on its next turn?** We put a small estimator beside each animal in a research copy of the sea. It learned from that animal's own local experience. We scored its estimates before trying a separate experiment that let the controller use them. The game, its saves and its two ecologies are unchanged.

**The most useful result is a mistake you can replay.** In Sea 709, Bela's last 13 similar windows all included contact. The next one didn't. The read-only example below lets you stop before the outcome. The estimates sometimes picked up an approaching encounter, but the simpler proximity check won overall. Forecast steering failed on natural decisions and left the turning and survival safeguards unresolved.

## Two estimates for Bela

In Second Nature Sea 709, era 1, follow **Bela #2**. Both estimates cover four decisions. At tick 1,730 Bela's close-neighbour sensor was off and there had been no contact in the preceding 24 ticks. The estimator still gave contact a high score. At 1,760, after a recent contact, it gave an even higher score.

| Issued | Earlier windows with contact in that bin | Research score | All past windows | Earlier forecast sampled from history | Without turn or pace | Proximity check | Revealed | Contact |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 1,730 | 13 of 15 | 0.708 | 0.312 | 0.079 | 0.644 | 0.182 | 1,754 | Yes |
| 1,760 | 13 of 13 | 0.787 | 0.324 | 0.670 | 0.688 | 0.190 | 1,784 | No |

These are selected cases. The event is contact with **any** neighbour. A high score says nothing about which animal, a transfer or intent. The waiting time and the error are part of the observation. In ordinary Sea 709 the same serial and ticks give scores of 0.224 and 0.248, both followed by no contact. The two worlds have separate histories.

Try the [read-only example](../Tests/Forecasts/View.cjs) with Node.js. The arguments select the ecology, animal ID, decision tick, horizon and viewing tick. The first command withholds the result until the next tick.

```powershell
node Tests/Forecasts/View.cjs social 2 1730 24 1753
node Tests/Forecasts/View.cjs social 2 1730 24 1754
node Tests/Forecasts/View.cjs social 2 1760 24 1784
node Tests/Forecasts/View.cjs wild 2 1730 24 1754
```

**Observer decision.** Keep this as an optional, explicitly labelled research replay with counts and mistakes. Leave live numerical odds and claims that Bela anticipated the encounter out of the inspector. There is a useful teaching example here, but we haven't tested player comprehension. The research program produced these estimates alongside Bela's own controller.

The [issued values](Data/9.3/Forecasts/Score/Issued.csv) and [observed results](Data/9.3/Forecasts/Score/Revealed.csv) are separate. Keys include the recorded run, seed, rule set, era, serial ID, decision tick and horizon. The [query checks](../Tests/Forecasts/Inspect.cjs) cover missing data, earlier cursors, a changed run, different rules, another era and death before the expected decision. For example, social #13's estimate at tick 1,529 closes at death at 1,531. The [other examples](Data/9.3/Forecasts/Score/Examples.csv) also include cold starts, missed meals and large energy errors.

## What the estimator could see

The [online tables](../Tests/Forecasts/Model.h) start empty at every birth and reseed. They use 784 bytes per animal for both horizons. They receive the strength and relative direction of the nearest solitary food or remains signal and of the nearest visible neighbour, the animal's visual reach, energy, close-neighbour flag, turn and pace. Neither absolute location nor anyone's identity enters a table. The estimator gets no teacher, inherited fit, future state, random draw or score for a turn it didn't take.

The first test used the unchanged 9.0 actors. Issue an estimate after sampling a decision and applying the hand adjustment, **before moving**. Observe at the next decision or the fourth decision, six or 24 ticks later (0.375 or 1.5 seconds). For example, a six-tick contact estimate issued at 1,744 covers the contact passes of ticks 1,744 through 1,749. Reveal it at the beginning of decision 1,750.

| Measurement | What counts |
| --- | --- |
| Range change | Final minus initial range on the solitary food receptor, in world units. No signal reads as the visual limit. A change of source, disappearance or consumption can increase this distance sharply. |
| Contact | At least one entry into the engine's exchange range with any neighbour in either direction. Repeated contact counts. A gift or drain need never occur. |
| Food hit and amount | Any positive food credit and total food absorbed from lights, pearls and remains. Gifts and drains are separate. |
| Personal energy change | Final reserves minus starting reserves. Includes movement, signalling, transfers and the cost of budding. |

There are 13 bins per cue, with absence and four ranges crossed with three heading categories. The heading uses a single projection of the turn. Food and range use the food bins, contact uses neighbour bins, and non-food energy change uses three reserve bands crossed with close-neighbour presence. The energy estimate adds expected food to the latter change. Each bin mean is shrunk toward the same animal's overall mean for that horizon with six observations' weight. Empty histories start at zero.

The [recorder](../Tests/Forecasts/Results.h) holds four pending decisions per animal. At each decision it scores the previously issued values, updates only from completed windows, then prepares a new estimate. Death closes open windows. We count food and contacts through death, assign zero remaining energy and leave final range unavailable. A dead body teaches no new example. Decisions whose scheduled horizon exceeds the 30-minute observation limit are set aside even if death occurs early. The distinction keeps a terminal event from deciding eligibility.

## Accuracy on unseen outcomes

The 24 development seeds 71001–71024 ran in ordinary wild and Second Nature rules. The six-tick scores cover 3,875,240 ordinary and 3,998,661 social decisions. The 24-tick counts are 3,872,436 and 3,995,575. Windows overlap, animals share a world, and the two rule sets share seeds. We average within each sea, then give each seed equal weight within its own ecology.

These are **mean squared errors**, with Brier scores for contact and food hit. Lower is better. The comparison uses the same body's running mean of completed outcomes without splitting them by local conditions.

| Target | Ordinary, 6 ticks | Running mean | Ordinary, 24 ticks | Running mean | Second Nature, 6 ticks | Second Nature, 24 ticks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Range change | 284.37 | 339.85 | 1268.20 | 1589.99 | 280.08 | 1244.49 |
| Contact | 0.0569 | 0.1000 | 0.1073 | 0.1495 | 0.0559 | 0.1048 |
| Food hit | 0.0182 | 0.0239 | 0.0643 | 0.0853 | 0.0181 | 0.0638 |
| Food amount | 3.648 | 4.752 | 15.555 | 20.317 | 3.610 | 15.186 |
| Energy change | 12.751 | 13.385 | 51.256 | 53.710 | 12.802 | 51.263 |

Movement added a small amount of information. Against identical tables with turn and pace set to zero in the bin calculation, the ordinary six-tick contact error changed by −0.00197 [−0.00284, −0.00105]. The 24-tick food amount error changed by −0.209 [−0.269, −0.141]. The change in energy error was small. At 24 ticks the ordinary estimator predicted a mean **gain of 0.044** while the animals **lost 0.403** on average.

We also compared with a zero change or no event, with a forecast sampled from this body's previous 16 decisions, and with a second fit frozen after decision 64. The last uses at most 63 one-step or 60 four-step examples, all resolved by then. From decision 65 onward ordinary contact error was 0.0507 online against 0.0871 frozen at six ticks and 0.0964 against 0.1395 at 24. Longer-lived animals supply more of those later decisions.

**Calibration matters.** In the highest ordinary six-tick food-hit band (at least 0.75), 383 predictions averaged 0.981 while the observed frequency was 0.125. With more than 64 decisions only 32 such cases remained, across nine seas. The 0.25 to under 0.50 band still averaged 0.353 against 0.668 observed over 33,663 later decisions. Six-tick contact in the same band averaged 0.361 against 0.547 observed over 217,605 later decisions. Reliability bins pool individual decisions to expose support and rare errors. Their counts do not represent independent replications.

[Per-sea scores](Data/9.3/Forecasts/Score/Scores.csv) · [Prediction errors and means](Data/9.3/Forecasts/Score/Accuracy.csv) · [Paired changes in error](Data/9.3/Forecasts/Score/Contrasts.csv) · [Calibration](Data/9.3/Forecasts/Score/Calibration.csv) · [Death and cutoff counts](Data/9.3/Forecasts/Score/Worlds.csv)

### Was contact already obvious?

After seeing the calibration errors we added a simpler comparison on the same trajectories. It tracks each animal's contact frequency in four situations, using just the current close-neighbour flag and whether any exchange-range contact occurred in the preceding six or 24 ticks. It uses the same shrinkage and excludes the first 64 decisions from scoring. Replaying this diagnostic reproduced all primary score records byte for byte.

| Contact Brier score after decision 64 | Ordinary, 6 ticks | Ordinary, 24 ticks | Social, 6 ticks | Social, 24 ticks |
| --- | ---: | ---: | ---: | ---: |
| Proximity check | 0.0309 | 0.0875 | 0.0300 | 0.0846 |
| Forecast | 0.0507 | 0.0964 | 0.0497 | 0.0940 |

Repeated contact explains much of the gap. With both flags present in ordinary seas, the six-tick observed rate averaged 0.985, the simpler estimate 0.777 and the forecast 0.473. With **neither flag** present the forecast did better at 24 ticks in every sea. Its change in error was −0.01044 [−0.01157, −0.00923] in ordinary seas and −0.00939 [−0.01040, −0.00827] in Second Nature. That exploratory subset gives a reason to show the first Bela example. It cannot establish a general advantage.

[Contact totals by seed](Data/9.3/Forecasts/Score/Contacts.csv) · [Proximity comparisons](Data/9.3/Forecasts/Score/Proximity.csv)

## Does steering help?

**No. Keep the existing controller in both ecologies.** The trained readout failed to improve on both the original and simple guidance in natural scenes or on changing tasks. The safety checks also leave material harms open.

For steering we used the other 24 development seeds, 71025–71048. The [turn readout](../Tests/Forecasts/Steering.h) has to act **before** the new motor sample. It estimates the consequences of continuing with the previous turn and pace, using current local sensations. The scored estimates above instead knew the chosen controls. Neither experiment can inspect a candidate future.

We added ten zero-initialised weights to the turn score, one per target and horizon. They use the existing temporal-difference error, exploration score, 0.84 trace decay and learning rate. The critic, normalisation, hidden layer and other outputs retain their existing rules. Extra weights and tables start fresh with each life. A matched readout duplicates the first ten non-constant sensors. A third uses a deterministic sample of this animal's earlier forecasts. The simple cue adds 0.42 toward the lateral solitary food or remains signal, otherwise toward paired food, after the hand adjustment. It leaves a missing or centred cue alone. All steering starts at maturity after at least 64 decisions.

### One turn in the same body

Every 12 seconds from minute one we considered adults due to decide on the next tick. A hash of seed, tick and ID chose at most one. The three added readouts had tracked the same actual past decisions without affecting the sea. This tests a single use of those weights on an unchanged history. It cannot reconstruct what the same animal would have learned under a lifetime of different steering.

Each [copy](../Tests/Forecasts/Branches.h) started from the same body, learner and native state. We checked the sensory vector, incoming memory, extra inputs, exploration noise and random state at the turn. All other decisions followed ordinary rules. All **6,620** original six-second copies matched the continuing native context byte for byte. There were 340 unfilled slots out of 6,960. No candidate was dropped based on its future. Food counts through death. Dead subjects have zero remaining energy. Later draws can diverge. In 33 ordinary and 29 social forecast copies the random state at six seconds differed from the reference.

| Food in 24 ticks | Scenes | Original | Forecast | Duplicate | Shuffled | Direction cue | Forecast higher / lower / tied vs original |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Ordinary | 3,314 | 1.093 | 1.097 | 1.092 | 1.093 | 1.337 | 2 / 2 / 3,310 |
| Second Nature | 3,306 | 1.169 | 1.160 | 1.178 | 1.169 | 1.373 | 6 / 4 / 3,296 |

Against original, the 24-tick changes were +0.00363 [−0.000001, +0.01088] and −0.00884 [−0.02361, +0.000001]. Against the simple cue they were −0.241 [−0.312, −0.172] and −0.213 [−0.306, −0.123]. The actions had different magnitudes. The mean absolute turn change was 0.0049 and 0.0046 with forecasts versus 0.390 and 0.391 with the cue. Tiny numerical differences count in the table. At six seconds forecast food changed by −0.030 and −0.034 against original, and survival matched in every pair. Sparse changes give little evidence about mortality.

Two [selected natural trials](Data/9.3/Forecasts/Steer/Cases.csv) illustrate the limits.

* In ordinary Sea 71031, era 1, #57 turned +0.451 at tick 7,489. The forecast copy turned +0.470 and reached 12.54 food by tick 7,512 against zero. Both matched-size alternatives reached 12.54 and the cue reached 12.55. By six seconds the original had reached 12.53.
* In Second Nature Sea 71039, era 1, #2 turned +0.525 at tick 2,113 and absorbed 9.48 by tick 2,136. The forecast copy turned +0.563 and got zero. The duplicate missed too. The shuffled and cue copies got 9.48. The original still had one more meal's worth of food than the forecast copy after six seconds.

### Changing scenes

At minute boundaries with a second adult available we also placed the same animal in short artificial courses on both sides. We reset position, velocity, heading, held material and surroundings on copies. The body, previous learner state and current reserves remained. The next observation can include that abrupt change. Normal rain and feeding still run. Each course had 1,330 ordinary and 1,320 social trials, counting both orientations. The single turn precedes the change. There is no warning of a switch. These tests measure consequences of the first choice, with ordinary decisions thereafter.

| Food change over 24 ticks | Ordinary vs original | Ordinary vs cue | Second Nature vs original | Second Nature vs cue |
| --- | ---: | ---: | ---: | ---: |
| Light crossing the path | <0.001 gain | +0.610 | −0.008 | +0.810 |
| Veiled neighbour near a pearl | −0.0001 | −0.779 | −0.006 | −0.774 |
| Pearl with a partner ready to drain | −0.007 | −0.116 | <0.001 loss | −0.074 |
| Three lights switching sides after six ticks | −0.107 | +5.932 | +0.039 | +6.362 |

The initial direction cue can point the wrong way after a switch. On that task the ordinary forecast copy did worse than the original [−0.183, −0.045]. The social change spanned zero [−0.033, +0.107]. The darkened neighbour disappeared from the next decision in about 99% of trials. In the risky meal course the average number of drains suffered was about 0.91 in both rule sets, unchanged from the original in every matched trial.

### Steering across whole seas

We ran all five arms for 30 minutes, with the chosen intervention active at every eligible turn. Subsequent selection, learning, deaths and random draws could all change.

| Measure | Ordinary original | Ordinary forecast | Ordinary cue | Social original | Social forecast | Social cue |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Food per 100 Lume-seconds | 84.28 | 83.92 | 87.81 | 86.47 | 85.60 | 88.92 |
| Sustained turning, percent | 0.126 | 0.188 | 0.042 | 0.120 | 0.207 | 0.043 |

The forecast lost 3.89 food per 100 Lume-seconds [−6.48, −1.56] and 3.31 [−6.07, −0.64] against the cue. Compared with original, the changes were −0.37 [−3.28, +2.51] and −0.87 [−4.57, +2.80]. This comparison does not establish that the cue itself would be safe to adopt.

Sustained turning counts body-ticks from the 96th consecutive tick with the same turn sign and magnitude above 0.7. At minute 30 the change against original was **+0.062 percentage points [−0.028, +0.187]** in ordinary seas and **+0.087 [+0.005, +0.172]** in Second Nature. Neither upper bound cleared +0.10. Neither cleared it at minute 10 either. In ordinary Sea 71046 the rate rose from 0.41% to 1.60%. The change in offspring survival to 60 seconds was −0.98 points [−1.80, −0.22] in ordinary seas and +0.30 [−0.72, +1.25] in social seas. These are descriptive harms and uncertainties on development seeds.

[Per-sea trials](Data/9.3/Forecasts/Steer/Trials.csv) · [Paired comparisons](Data/9.3/Forecasts/Steer/Pairs.csv) · [Whole seas](Data/9.3/Forecasts/Steer/Worlds.csv) · [Effects and safety margins](Data/9.3/Forecasts/Steer/Effects.csv)

## A separate ecology test

**Keep the present upkeep and cover rules.** We used the original learner throughout this test. There was no forecast code in the ecology executable. The 24 ordinary seeds 71001–71024 each ran for 30 minutes under four conditions. The [main feeding screen](LongWatch.md) had **zero overlap in all 96 runs**. That screen needs three adults of each pattern simultaneously, based on completed eligible lives only. The denominator includes empty time. Half an hour offers limited opportunity to measure sustained specialisation.

* **Combined upkeep** added 0.24 × (fang × armour)² per second before terrain, zone and material modifiers. Either trait alone adds zero. The uniform comparison charged the same pre-modifier mean rate measured on each original sea. Changed trajectories can accumulate different costs. The body-time mean of fang × armour was 0.171 with combined upkeep, 0.202 in the original and 0.232 under the uniform charge. The change was −0.031 [−0.087, +0.021] against original and −0.062 [−0.121, −0.005] against uniform. Four combined-cost seas reached extinction versus two originals.
* **Extra shallow cover** doubled the shallow contribution to concealment from 0.16 to 0.32 after first landing. Each copy used its original sea's exact ambient arrival ticks and food types, while drawing the ordinary random values and placing food in its own evolving habitat. Starting and reseeding lights also had equal total counts at 30 minutes. The two reseeds occurred at different times. Nutrition, placement, consumption and recycling could still differ. Among non-close visibility checks on shallow targets, the fraction visible changed by −1.78 points [−3.98, +0.35]. Total births fell by 28.7 per sea [−55.3, −4.5]. Food per 100 Lume-seconds changed by −1.51 [−3.88, +0.68].

[Physical changes](../Tests/Forecasts/Opportunity.h) · [Worlds](Data/9.3/Forecasts/Ecology/Worlds.csv) · [Ecology comparisons](Data/9.3/Forecasts/Ecology/Effects.csv)

## Repeat the study

Use 9.0 at `01462fd` with this study directory. The recorded runs used PowerShell 7, Node 24, MSVC 14.44.35207, Windows SDK 10.0.26100.0, C11 and strict floating point. From the project root run each command separately.

```powershell
./Tests/Forecasts/Run.ps1 -Phase Score -Check
./Tests/Forecasts/Run.ps1 -Phase Steer -Check
./Tests/Forecasts/Run.ps1 -Phase Ecology -Check
```

Add `-Smoke` to run the first seed of a phase and compare seed-level records only. Add `-ReportOnly` to check a previous run from its raw files. The [runner](../Tests/Forecasts/Run.ps1) compiles instrumented copies under `Saved/Forecasts`. Each phase uses one serial process. All three use the [9.0 field survey](../Tests/Social/Survey.c) with its original exposure, birth, extinction, shelter, turning and feeding definitions. The [analysis](../Tests/Forecasts/Report.cjs) checks all original measurements and world, tide and social hashes at minutes 2, 10, 12 and 30 against the [archived controls](Data/9.0/Field/Field.csv).

The scoring program separately reproduces Sea 709 at tick 9,600 under both rule sets. In a timing test we add ten units to a measurement **after** issuing the first forecast. The stored estimates remain identical. The short table sees the difference after six ticks and the long table after 24. The full scoring record including controls, diagnostics and pending windows occupies 4,416 bytes per ID. No packaged performance or save-format change was tested.

In the tables, `social=0` is ordinary and `social=1` is Second Nature. `warm=1` begins at decision 65. For probability bands the lower edges are 0, 0.01, 0.05, 0.10, 0.25, 0.50 and 0.75. For continuous values the six boundaries are −2, −1, 0, 0.5, 1 and 2, after dividing range by ten. In the steering records arms 0–4 are original, forecast, duplicate, shuffled and cue. In ecology records variants 0–3 are original, combined, uniform and cover. In the paired trials `received` counts drains suffered, `joined` counts shared meals and `rng24` flags a difference in the random state at the 24-tick endpoint. The complete trial rows remain in `Saved/Forecasts/Steer/Choices.csv` after a run.

Intervals use [10,000 paired resamples of whole seeds](../Tests/Balance/Stats.cjs). For world-level extinction and shelter differences, conservative bounds on the two discordant proportions retain uncertainty even with zero observed differences. The safety margins follow the [9.0 field checks](Data/9.0/Field/README.md). A positive margin clears that individual comparison. A blank means it was inapplicable. All estimates are exploratory, with multiple comparisons and reused development worlds. Equivalent controls across studies count once. No new confirmation sample was used.
