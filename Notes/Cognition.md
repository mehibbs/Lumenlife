# The cost of thought

How much of a parent's experience helps one child? Would a Lume benefit from paying for a tenth memory cell?

**Keep the existing inheritance rules and ten-cell controller in both ecologies.** Motor transfer helped early feeding in ordinary seas. Later policies also performed better in a controlled feeding task, even with learning frozen. The experiments did not establish an evolved improvement in learning, a dependable reproductive advantage from changing transfer, or a benefit from pricing memory. The [family comparison](#what-family-can-show) has a separate, descriptive use.

All results use previously studied development seeds. We pair arms within the same sea, average repeated trials there, then weight each sea equally. Brackets give exploratory 95% intervals from [10,000 paired resamples](../Tests/Balance/Stats.cjs) of whole seeds. There is no adjustment for the many comparisons. Rare outcomes and all-zero screens are particularly uncertain. Repeated arms, shared prefixes and the two ecologies on a seed do not create extra independent samples.

## Repeating the earlier experiments

The [historical population experiment](Horizons.md#across-generations) changed **every birth**. We repeated its training phase on the original research snapshot `5cdd186`. All 144 world rows and 106 effect rows matched the archive. These are the same 24 development seas, 71001–71024, each followed for half an hour. Rates use credited food per 100 Lume-seconds.

| Transfer in every generation | Mean food rate | Change in births per sea against ordinary |
| --- | ---: | ---: |
| Ordinary | 87.15 | — |
| Omit immediate parental changes | 81.34 | −45.54 [−75.88, −17.29] |
| Vary the transfer multiplier | 84.45 | −15.13 [−41.46, +13.67] |

The mean multiplier among survivors differed from its neutral control by +0.014 [−0.057, +0.083]. A population-wide change alters competition, which bodies reproduce and the opportunities their descendants encounter. The same-birth test isolates a different effect.

## One birth, eight starting policies

The [native experiment](../Tests/Cognition/Birth.c) samples the first bud in each occupied minute of the first hour on ordinary seas 71001–71048. Serial order breaks ties. In Second Nature it samples the first bud in each occupied five-minute interval of the first half hour on 71001–71024. A child enters before its later fate is known.

The [eight masks](../Tests/Cognition/Transfer.h) keep or omit three contributions to the child's initial weights. Add the listed bits to keep more than one.

| Bit | Contribution from the immediate parent | Rule before clipping |
| ---: | --- | --- |
| 1 | Motor, including the 16 social readout weights in Second Nature | 0.68 of change, then ×0.97 |
| 2 | Recurrent | 0.52 of change, then ×0.986 |
| 4 | Hand | 0.60 of change, added after scaling the starting weights |

Mask 0 preserves ancestral weights and mutation. Mask 7 keeps ordinary transfer. Each alternative uses the same mutation samples, body, terrain, admission order and initial random state. Both working weights and the origins used by later learning change together. The child starts with its own empty recurrent state, critic and experience tape. No social records pass to it. There is no intervention on later teaching or learning. The paths can diverge in encounters and subsequent draw order.

Food includes absorbed lights, pearls and remains. Gifts and drains are separate. Food and buds accumulate through death. A dead child's remaining energy and survival are zero. The first enrolled child in minutes 1–5 and, for ordinary seas, 31–35 also has 120- and 240-second endpoints. Every focal child has died by 240 seconds, so buds then are lifetime births. Grandchildren count only living second-generation descendants at that endpoint. Follow-up can extend beyond the sampling window.

Each full-transfer child must match the real admission byte for byte. Each full-transfer world must match the continuing native context at every measured endpoint. The frozen-parent check on 71001 requires all eight starts and 30-second outcomes to be identical in each ecology. The [checkpoints](Data/9.4/Cognition/Checks.csv) count endpoint matches through the indicated tick. Later matches complete in the follow-up.

### Food by age 30 seconds

The [eight policies](Data/9.4/Cognition/BirthMeans.csv) ran on 2,863 ordinary births and 144 Second Nature births. The groups differ in both sampling frequency and history. Compare rows within each column.

| Mask | Retained contribution | Ordinary | Second Nature |
| ---: | --- | ---: | ---: |
| 0 | None | 30.44 | 31.59 |
| 1 | Motor | 30.86 | 29.18 |
| 2 | Recurrent | 30.24 | 29.46 |
| 3 | Motor and recurrent | 31.61 | 30.84 |
| 4 | Hand | 30.49 | 30.40 |
| 5 | Motor and hand | 31.13 | 30.39 |
| 6 | Recurrent and hand | 30.49 | 27.83 |
| 7 | All three | 31.71 | 30.58 |

Full transfer against none reproduced the [earlier ordinary result](Balance.md#birth-experiment) of +1.26 food [0.16, 2.36]. The Second Nature difference was −1.02 [−5.02, +2.96]. Its wider interval covers both gains and losses.

For each component, [average over the four settings of the other two](Data/9.4/Cognition/Transfer.csv). The ordinary food changes were **+0.91 [0.17, 1.67] for motor**, +0.28 [−0.18, +0.72] for recurrent and +0.17 [−0.22, +0.55] for hand. With both other components present, motor transfer added 1.22 [0.31, 2.15]. In Second Nature its average change was +0.42 [−1.61, +2.42].

The longer follow-up included 96 ordinary children and 24 Second Nature children. In ordinary seas the full-minus-none food difference at 120 seconds was −2.58 [−15.45, +10.81]. Survival differed by 0.00 percentage points [−9.38, +9.38]. Lifetime buds differed by −0.073 [−0.313, +0.167] and living grandchildren by +0.021 [−0.198, +0.250]. In Second Nature the corresponding lifetime bud difference was +0.167 [−0.083, +0.417]. Neither small group resolves a reproductive advantage. The larger 30-second sample and smaller 120-second sample cannot establish that a benefit faded with age.

## Separating policies from bodies

The [common environment](../Tests/Cognition/Garden.h) uses the first bud in minutes 1–5 and the first in minutes 26–30. It crosses both initial policies with both physical trait sets in a single-animal water trial. Both learning and imitation genes stay at the late child's values. Each policy runs with and without direct parental changes, and with weight updates active or frozen. No teacher, materials, births or social encounters enter this exercise. A body effect includes swimming, detection radius, size and the energy converted from a meal.

Each of six practice offers starts with a single light 78 units ahead and to one side. The angle cycles through 0.30, 0.37 and 0.44 radians. The next six offers keep the layout, mirror it or turn it by a quarter turn further to the same side. Both starting sides have equal weight. Each offer lasts 60 ticks. Position, heading, speed, fatigue and energy reset between offers. Experience, traces, reward and memory continue. Matched arms share exploration draws. Practice intake must agree across layouts before the change. The outcome is **food energy on the last six offers**. This task can expose differences in performance on a common problem. It cannot establish why one family replaced another in the sea.

The [paired trial](Data/9.4/Cognition/Garden.csv) had 44 ordinary and 23 Second Nature seas with both donors in the same founding era. The missing ordinary pairs were 71014, 71016, 71029 and 71032. The missing Second Nature pair was 71009. All five seas remain in the natural birth experiment.

| Ordinary comparison with direct transfer | Practised layout | Mirrored layout |
| --- | ---: | ---: |
| Late minus early policy, averaging matched bodies | +6.02 [0.96, 11.13] | +4.97 [−0.22, +10.16] |
| Same policy comparison with learning frozen | +5.79 [1.86, 9.74] | +5.82 [2.16, 9.48] |
| Late minus early body, averaging matched policies | +1.91 [−0.70, +4.48] | +2.61 [0.23, 5.01] |
| Active minus frozen learning | +6.26 [4.35, 8.36] | −0.52 [−2.29, +1.33] |

On the practised layout the [difference in the benefit of learning](Data/9.4/Cognition/Interactions.csv) between late and early policies was +0.23 [−3.59, +4.01] in ordinary seas and −1.39 [−6.61, +3.43] in Second Nature. Late policies performed better even on the same bodies with learning frozen. These results leave any improvement in the ability to learn uncertain.

The rotated task had very few successes. With ordinary learning active the late policy beat the early one in only two of 44 seas, tying in the rest. In Second Nature it won in seven of 23, with 16 ties. Early policies averaged zero there.

## Paying for memory

The [capacity study](../Tests/Cognition/Capacity.c) changes one dimension in ordinary research copies. A binary marker controls whether the tenth, fastest recurrent cell is active. When dormant it contributes zero to the forecast, updated state and activation slope. The other nine cells still learn. Weight storage, mutation draws, exploration and the original learning and imitation genes are unchanged. A dormant cell can return in a descendant. This is a test of functional capacity. It measures no saving in CPU time or storage.

The [experimental price](../Tests/Cognition/CapacityHooks.h) is 0.000375 energy per active cell update. At one decision every six ticks, ten active cells cost 0.010 energy per second and nine cost 0.009. The debit enters both energy and reward after ordinary movement costs. The program checks the sum against the actual number of updates. This price is a modelling choice. There is no such charge in either released ecology.

| Arm | Cell count | Price |
| --- | --- | --- |
| tenFree, nineFree | Fixed | Zero |
| tenPaid, ninePaid | Fixed | Per active cell update |
| free | Inherited | Zero |
| paid | Inherited | Per active cell update |
| equal | Inherited | Share that tick's bill equally among animals deciding then |
| shuffled | Reassign the source at each birth | Per active cell update |

Each set of 30 founders starts evenly split. At each bud the marker flips with probability 1/16 using a separate deterministic stream. Each sea also carries 32 neutral bits with the same founding balance and mutation probability along the actual pedigree. These markers provide a measure of drift on that family tree. In the shuffled control the source is drawn with replacement from other living adults in that era, falling back to the parent if none is available. It breaks direct transmission without fixing the frequency after divergence. Equal sharing matches the bill for the decisions in that copy. Different trajectories can incur different totals.

All eight arms run for 30 minutes in each of 71001–71024. Each also runs with a 25% cut to the rate of new food input after minute 15. The two native contexts must agree at minute 15 within arm. The cut applies to the ordinary rain accumulator, leaving existing food, nutrition, remains and habitat rules intact. The last 15 minutes supply post-change births and food. Every bud in those minutes with at least 120 seconds of possible follow-up contributes survival and its own births through that age. The feeding screen uses the [9.0 survey](../Tests/Social/Survey.c) directly.

A second comparison changes **only the focal child** on otherwise ordinary trajectories in both supply conditions. Enrol the first bud in each of (16, 18] and (22, 24] minutes. Run nine and ten active cells each with and without the price. Preserve body, neighbours and inherited weights at admission. Count food and survival at 120 seconds, then all buds through death. The free ten-cell copy must match the continuing world byte for byte after 240 seconds.

### What the price bought

All [96 focal windows](Data/9.4/Cognition/Focal.csv) contained a birth. The [ten-minus-nine comparison](Data/9.4/Cognition/FocalEffects.csv) on priced copies changed lifetime births by −0.042 [−0.438, +0.375] with ordinary supply and +0.021 [−0.271, +0.333] after the cut. In the leaner sea the 120-second survival difference was +2.08 points [−4.17, +8.33]. Charging for updates changed the ten-minus-nine lifetime birth difference by +0.083 [−0.292, +0.479] there. The individual advantage remains uncertain.

Across the [384 population runs](Data/9.4/Cognition/Capacity.csv), inherited capacity at the individual price cost 0.947 and 0.945 energy per 100 Lume-seconds on average under standard and reduced supply. That is about 1.7% of movement, upkeep and signalling expenditure. The [main feeding screen](LongWatch.md#did-separate-populations-emerge) found zero overlapping ticks with three adults of each pattern in every run. The shuffle used another adult on 13,892 admissions and the parent on eight, counting both supply conditions.

| Individually priced inherited capacity after the cut, minus each control | Births per sea in the last 15 min | Offspring survival to 120 s, percentage points |
| --- | ---: | ---: |
| Existing ten cells, free | −0.58 [−18.04, +17.46] | +1.01 [−1.50, +3.25] |
| Inherited capacity, free | −3.67 [−21.50, +13.63] | −0.24 [−2.17, +1.77] |
| Equal sharing | +7.08 [−13.13, +26.08] | +0.27 [−1.90, +2.41] |
| Shuffled source | −1.00 [−17.33, +15.79] | −0.25 [−2.28, +1.68] |

One [population contrast](Data/9.4/Cognition/WorldEffects.csv) looked encouraging under ordinary supply. Charging the inherited controller instead of leaving it free added 0.026 [0.001, 0.052] buds through age 120 seconds per eligible child. After the cut the difference was −0.007 [−0.048, +0.037]. The change between environments was itself uncertain. Compared with equal sharing, the corresponding difference shifted by −0.048 [−0.089, −0.007]. None of the priced comparisons in the leaner environment established a gain in both family and field observations.

After the cut, 88.73% of 3,026 eligible births in the individually priced arm matched both parent and grandparent on the capacity bit. This is expected with infrequent mutation. At 30 minutes, 47.71% of living animals had ten cells against 51.94% for the [neutral markers](Data/9.4/Cognition/Markers.csv), a difference of −4.23 points [−16.20, +7.89]. Under ordinary supply the difference was −2.19 [−11.19, +7.06]. Even a wholly inactive marker in the fixed ten-cell priced arm differed from its neutral peers by −12.21 [−22.55, −1.43] under ordinary supply. Drift and the number of comparisons matter here.

## Two targeted repeats

Two observations prompted [additional runs](Data/9.4/Cognition/Repeat.csv) on the other 24 development seeds, 71025–71048. The choices were made after looking at the results. These repeats share seed identities with earlier studies. The [repeat effects](Data/9.4/Cognition/RepeatEffects.csv) stay separate from the first estimates.

**Recurrent transfer in Second Nature.** The repeat sampled another 144 births for 30 seconds and followed the first in each sea through life. In the first block, averaging across the four matched settings of motor and hand transfer, keeping the recurrent contribution added 0.146 lifetime buds [0.021, 0.292]. Six seas favoured retention and one favoured omission. Repeating the same comparison with 24 more lifetime observations gave −0.125 [−0.333, +0.083], with five seas favouring retention and eight favouring omission. The first result did not reproduce.

**Nine or ten paid cells in ordinary seas.** With ten active cells and standard supply, four of the first 24 seas went empty. With nine, none did. All four losses preceded the supply cut, so they recur on the identical prefixes of the lean runs. The repeat used standard supply only. Two ten-cell seas went empty against three nine-cell seas, including one seed that went empty under both conditions. The ten-minus-nine difference in surviving original founder lines changed from −0.375 [−0.625, −0.167] to +0.292 [0.042, 0.583]. Sustained turning changed by +0.103 percentage points [0.002, 0.234] in the first block and +0.0002 [−0.050, +0.056] on repeat. These sparse losses and inconsistent directions do not justify choosing either size on ecological grounds.

## What Family can show

**Try the comparison.** Open Family with **F5**, select a Lume and choose **Siblings** on its life card, or press **S** on the branch. The selected Lume stays in the first column. Left and Right page through the other children of that parent in birth order. Directory filters stay in place and do not hide relatives. At double size each page pairs the selected Lume with one sibling. Use Page Up and Page Down to scroll.

The time controls move the family record. Check the ecology above the tick, since ordinary wild and Second Nature can have different families in the same numbered sea. A later birth stays out of sight until it happens. Stepping back before the selected Lume joined returns to the tree. **Esc** goes back one step and **F5** closes Family. Opening the comparison makes no change to the sea.

**Explore Willa** opens the ordinary version of Sea 709. Select child #104 to compare the three siblings below. Move the cursor to tick 8,923. The second child's count is zero and the third child has yet to appear. One tick earlier only #104 is present.

The [family fixtures](Data/9.4/Cognition/Family.csv) come from the unmodified 9.0 core. At tick 9,600 in ordinary Sea 709, three living children of #83 share a founding line with 18 living members. Their parent has made 515 decisions. Their grandparent #62 died at tick 8,735. Founder #1 has no living line left.

| Sibling | Birth tick | Base learning rate | Chance to copy when eligible | Decisions | Lessons |
| ---: | ---: | ---: | ---: | ---: | ---: |
| #104 | 8,151 | 0.03734 | 67.52% | 241 | 3 |
| #115 | 8,923 | 0.03719 | 66.30% | 113 | 7 |
| #119 | 9,307 | 0.03296 | 64.48% | 49 | 0 |

The ledger retains the genes. The base actor step is 0.014 + 0.054 × the learning gene. The probability of accepting an eligible demonstration while young is 0.12 + 0.64 × the imitation gene. Lessons count recorded copying events. These siblings differ in age and encounters. None of those numbers grades learning success.

**Last turn** shows the latest turn preference followed by the actual command after exploration and any adjustment near materials. The two numbers can differ. A Lume with zero decisions has no turn yet. A dash means an observation is unavailable. The ledger keeps traits and births after a death or outside the rewind window. It does not retain the last decision or count of copied lessons for a dead Lume.

The research files also record the summed absolute hand-weight contribution after clipping and motor and recurrent contributions before clipping. The motor total excludes the extra social columns. These quantities have different scales and are left out of the sibling comparison.

In the [preference check](../Tests/Cognition/Recall.h), hold current senses and post-update weights fixed and recompute the turn preference with incoming recurrent values zeroed. In ordinary Sea 709, clearing just the incoming tenth value reversed the sign at 1,510 of 44,997 observed decisions through tick 9,600. In Second Nature the count was 1,029 of 39,335. Only decisions still observable at the end of their tick count. For #115 at tick 9,597 the preference was −0.0049 and became +0.0055 on that calculation. This tiny change precedes exploration and hand adjustments. A change of sign establishes sensitivity, with no guarantee of a changed movement or a benefit.

The [15 cursors](Data/9.4/Cognition/Views.csv) include the death of #41 and admission of #57 on tick 4,549 in ordinary 709, and the empty interval from 7,882 through 7,929 in 70020. Founder #54 enters the second era at 7,930 with a biological birth tick of 7,576. Each fixture is keyed by run, rules, seed, era, serial and visible tick. The observer rechecks earlier prefixes after later events and compares each final context to a clean replay. These fixtures support a descriptive sibling comparison independently of any change to the simulation.

### Checking the observer

The [comparison](../Source/Lumenlife/SiblingComparison.h) reads only rows visible in the current run. It groups siblings by a nonzero parent in one era. Founders have no recorded parent. At the entry tick it uses the existing picture. At an earlier available tick the [observer](../Source/Lumenlife/SiblingComparison.cpp) takes one copy of a checkpoint and advances at most 159 ticks for the whole family. Paging and zooming reuse that result. No extra field is stored per life or added to a save.

Run `./Tests/Cognition/Run.ps1 -Phase Siblings` for the [standalone test](../Tests/Cognition/Siblings.cpp). It checks 42 fixture records against exact pictures, including ticks kept only in the test archive, plus classic Sea 306, stream mismatches and continuation. With the 9.1 core, grouping 150,000 synthetic rows took 0.54 ms at p95 over 100 samples. Copying a checkpoint, advancing 159 ticks and reading the group took 11.75 ms in ordinary Sea 709 and 10.29 ms in Second Nature at p95 over 20 samples each. Every copy matched the original at tick 9,600 after one more step. These are shared-machine timings without rendering.

With a compiled editor module, run `./Scripts/VerifySiblings.ps1 -Editor -Width 1280 -Height 720`. For a packaged game use `./Scripts/VerifySiblings.ps1 -Windows <package folder>`. The [offscreen test](../Source/Lumenlife/SiblingProof.inl) uses the actual recording limit, pointer and keyboard controls, all three sizes, opening from rewind, two ecologies, the sound cursor and an isolated save directory. Audio output is disabled.

The editor passed all nine views at 960 × 540, 1280 × 720, 1920 × 1080 and 3440 × 1440. At normal text size the full comparison fits without scrolling, including the explanation for missing readings. After closing Siblings, opening and closing Places and cancelling a quit through Settings preserved the original focus, speed and cursor at tick 9,600.25. None of the four runs wrote a world save.

## Reproduce

Use Lumenlife 9.0 (`01462fd`) with [these test sources](../Tests/Cognition/) and their data. The recorded environment used PowerShell 7, Node 24, MSVC 14.44.35207 and Windows SDK 10.0.26100.0 with strict floating point. Run from the project root. Each phase uses one native worker. Only source copies and scratch outputs under Saved are modified.

```powershell
./Tests/Cognition/Run.ps1 -Phase Birth
./Tests/Cognition/Run.ps1 -Phase Capacity
./Tests/Cognition/Run.ps1 -Phase Family
./Tests/Cognition/Run.ps1 -Phase Repeat
./Tests/Cognition/Run.ps1 -Phase Report -Check
```

For a quick check use `-Smoke` in all five phases and omit `-Check`. This runs 71001, 71025 and both family seeds under `Saved/Cognition-smoke`. The full report checks the archived data under [9.4/Cognition](Data/9.4/Cognition/). To repeat the historical population experiment, extract the [historical snapshot](EarlierStudies.md#reproduce-the-historical-runs) and run `./Tests/Horizons/Run.ps1 -Phase Train -Workers 1` there. Its Worlds and Effects rows are subsets of the [historical results](Data/Horizons/).

### Reading the tables

- [BirthMeans](Data/9.4/Cognition/BirthMeans.csv) gives averages within a sea, mask and endpoint. In [Transfer](Data/9.4/Cognition/Transfer.csv), `given-others` keeps both other components present. Other single-component rows average over the four settings. Survival is a fraction here and in [Focal](Data/9.4/Cognition/Focal.csv). Positive and negative count seeds, with ties omitted from both.
- [Garden](Data/9.4/Cognition/Garden.csv) uses patches 0, 1 and 2 for practised, mirrored and rotated. Policy, body and learning comparisons retain normal transfer. The transfer comparison uses active learning. [Interactions](Data/9.4/Cognition/Interactions.csv) contrasts the learning benefit in late and early policies, the ten-cell advantage with and without charges, and each population contrast with and without the food cut.
- In [Capacity](Data/9.4/Cognition/Capacity.csv), `lean=1` means the cut. Exposure counts bodies before each step. Cost excludes the experimental charge. `probes` samples every sixteenth decision per animal with all ten cells active. `flips` counts preference sign reversals after omitting the previous tenth value. [WorldEffects](Data/9.4/Cognition/WorldEffects.csv) gives survival, extinction, shelter and sustained turning in percentages. Turning counts ticks from the 96th consecutive same-sign control beyond 0.7. Lines count original roots with living members. A new era does not restore a lost line.
- [Markers](Data/9.4/Cognition/Markers.csv) compares living marker frequencies in percent against the mean of the 32 neutral markers. The tested bit is inert with fixed capacity. Parent matches pool all buds. Three-generation matches pool births after minute 15 with a recorded grandparent. [Repeat](Data/9.4/Cognition/Repeat.csv) retains social food through 30 seconds, survival at 120 and lifetime buds by mask, plus the two ordinary fixed-size runs. The social tick, epoch and ID identify the longer follow-up.
