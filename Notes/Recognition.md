# Can a Lume learn to distinguish two familiar neighbours?

A Lume can receive a gift from one neighbour and open a pearl with another. Its older affinity score can reach the same value for both. Can it learn a different response to each history?

**In a controlled task, yes, with a modest effect.** On 256 new controller seeds the ordinary learner chose the rewarded turn on 54.70% of matched tests after practice, compared with 50% using only the older sensations. Reversing the rule made performance worse than chance at first. Free-living animals sometimes acted differently when a particular memory changed. These observations leave the value of selective partnerships open.

## Two histories with equal affinity

The [native test](../Tests/Social/Recognition.c) uses the real gift and pearl routines to build two standard histories. A founder receives three gifts from one peer and shares three meals with another. We set up the encounters in a clearing, equalise energy and pose, and apply ten one-second fades to the added memories. Both older scores are held at +1. The two sets of 32 original sensations must match byte for byte. One of the four new inputs carries a gift trace in one case and a meal trace in the other, of equal strength. An unfamiliar third animal has zero affinity and no history.

The test reuses those sensory snapshots. Each seed supplies the same starting Lume to both mirrored poses and both assignments of the rule. In one assignment the gift history pays for a positive turn and the meal for a negative turn. In the other the rewards are reversed. The scoring rule and peer IDs stay outside the network. Each step feeds a pseudorandomly chosen history to the ordinary response routine. A correct turn earns +11 and an incorrect turn costs 11 on the next update. After 128 decisions the two rewards switch sides for 128 more, then return to the first rule for the final 128. We keep the same learning state through both switches. The frequent, strong feedback and repeated cues make this a laboratory task.

Each decision also has two matched tests. Starting with identical incoming memory, weights, last reward and exploration draws, evaluate each history once. Restore the body, social state and draw stream before the training decision. Its turn must match the corresponding test. The average accuracy of those two tests isolates discrimination from a general tendency to turn one way. Swapping histories with two opposing labels makes the swapped score exactly complementary. A frozen founder and a learner with only the older inputs have identical responses to the two histories and so score exactly 50%. A control with unrelated rewards also averages 50% across opposite assignments. The unfamiliar control measures one stranger response against the scheduled target on each trial.

### What changed with practice?

| Matched test | Development, 64 seeds | Confirmation, 256 seeds |
| --- | ---: | ---: |
| First rule, first 32 decisions | 51.51% | 51.85% |
| First rule, last 32 | 55.20% | 54.70% |
| Reversal, first 32 | 46.59% | 47.45% |
| Reversal, last 32 | 50.71% | 50.36% |
| First rule restored, first 32 | 50.22% | 50.79% |
| First rule restored, last 32 | 52.48% | 53.04% |

After the initial assay on 65001–65064 we fixed one primary comparison for 93001–93256, before running those controllers. In decisions 97–128 of the first rule the mean gain over older inputs had to reach two percentage points with a positive lower bound. **The gain was 4.70 points [4.16, 5.27].** Of the 256 seeds, 212 were above chance, 38 tied and six were below. Swapping the histories gave 45.30%. In the training decisions themselves the learner scored 54.84%, compared with 49.87% using the older inputs and 49.98% on the unfamiliar tests. The paired gain over older inputs on those decisions was 4.97 points [4.21, 5.76].

The first reversed block scored 47.45% [47.06, 47.83]. Even at the end of reversal, 95 seeds tied at chance and 84 remained below it. The final restored block scored 53.04% [52.53, 53.58]. Learning a distinction in this task gives little assurance that a Lume can quickly relearn a changed rule.

[Development scores](Data/9.0/Recognition/Training.csv) · [Confirmation scores](Data/9.0/Recognition/Confirmation.csv) · [Paired differences](Data/9.0/Recognition/ConfirmationDifferences.csv) · [Individual controller results](Data/9.0/Recognition/ConfirmationSeeds.csv)

## Returns in ordinary seas

We followed the first half hour of each of 24 previously studied wild seeds, 71001–71024, with social memory enabled. After a gift, drain or shared meal we required a separation beyond 300 units, sampled every half second. This exceeds the maximum visual range. At least ten seconds after the most recent exchange the other animal had to be the nearest visible neighbour, 40–100 units away. We took the first qualifying decision per ordered pair and excluded direct parent–child pairs. Other relatives could qualify. Both directions and overlapping windows are possible. Sea 71009 reached a second era and remained in the sample.

There were 8,116 qualifying returns. The focal Lume still held the latest contact in 5,997. One of those had no other memory to substitute, leaving **5,996 matched decisions**. We reran each from the preceding tick on isolated test copies. The ordinary replay had to reproduce the entire native context at the decision tick. We retained the older affinity on every copy and changed just one decision. Subsequent learning and interactions ran normally.

| Change at that decision | Turn sign changed | Contact category changed | Either changed | Seas with either |
| --- | ---: | ---: | ---: | ---: |
| Hide all four added inputs | 76 | 104 | 176 | 24/24 |
| Substitute another remembered neighbour | 20 | 37 | 57 | 21/24 |
| Use the social motor weights at birth | 39 | 59 | 98 | 23/24 |

The substitute came from the same animal's other retained records, choosing the closest familiarity value and using a deterministic hash to break ties. The birth-weight test replaced only the four added columns' contribution to the motor scores for that response. The network still computed its ordinary updates. The three contact categories come from the actual motor after exploration, below −0.28, above +0.28 or in between. A transfer also requires physical contact and eligibility.

The development check required a category change after masking in more than half of the seas. All 24 had at least one. The sea-weighted rate of a turn sign or contact category change was 2.77% [2.34, 3.20] with masking and 0.89% [0.67, 1.10] with substitution. Over the six seconds including the decision, substitution changed whether the focal gave to this peer in five windows, drained it in five and shared a pearl with it in one. The mean remaining energy difference, observed minus substituted, was −0.035 [−0.078, +0.002], counting a dead animal as zero. Later random draws may diverge. This test establishes some individual consequences without establishing a reliable survival, feeding or partnership advantage.

**One adverse example.** In Sea 71001, #271 and #253 exchanged drains at tick 21,538 and were over 300 units apart at 21,704. At 21,932, #271 sensed #253 about 76 units away. The contact motor read +0.312 with #253's record and +0.270 using #264's record. The pair shared a pearl in the next six seconds only on the substituted path. This example was selected after looking at the results. Crossing a motor threshold alone cannot explain every later change.

[Sea checks](Data/9.0/Recognition/Checks.csv) · [Per-sea counts](Data/9.0/Recognition/Seas.csv) · [Field estimates](Data/9.0/Recognition/Field.csv) · [Examples including quiet outcomes](Data/9.0/Recognition/Examples.csv)

## Reproduce

Use PowerShell 7, MSVC x64, the Windows SDK and Node.js. The checked run used MSVC 14.44.35207, SDK 10.0.26100.0 and Node.js 24. The [runner](../Tests/Social/Recognition.ps1) compiles a diagnostic copy under Saved with strict floating point and checks every insertion point. The test interventions stay in that copy. The game contains no reward task or intervention controls.

```powershell
./Tests/Social/Recognition.ps1 -Smoke -Check
./Tests/Social/Recognition.ps1 -Workers 2 -Check
./Tests/Social/Recognition.ps1 -Confirm -Check
```

Smoke runs all 64 development controllers and Sea 71001. The second command runs all development tests, the third only the 256 confirmation controllers. Add `-ReportOnly` to reanalyse existing files. The field run checks its final state against a second unobserved context, verifies the counts of recorded exchanges and retains the world, tide and social hashes. Confirmation exercises the controlled task alone. The field worlds also occur in the population survey and count only once as independent seas.

The [analysis](../Tests/Social/Recognition.cjs) averages mirrors and reward assignments within controller seed, or observations within sea, before comparing groups. Intervals resample whole paired seeds with replacement 10,000 times using seed 94151, taking sorted draws 250 and 9,750 from one. Secondary estimates are descriptive, with no adjustment for multiple comparisons. The summary tables use percentages for accuracy and rates, percentage points for differences and native units for energy.

In the training summaries, `through` gives the end of a 32-decision block and `Training` on a metric identifies the single scheduled decision. The per-seed tables keep the first and last blocks. In field results `nonzero` counts seas with nonzero values and `total` pools counts or differences. Gift, take and pearl measure whether event occurrence changed. The net columns subtract the test copy from the ordinary path. Examples take the first case per sea, intervention and event type. The last exchange's `kind` adds 1 for giving, 2 for receiving, 4 for sharing, 8 for taking and 16 for losing energy to a drain. The quiet row means all five reported categories agreed. Continuous responses can still differ.
