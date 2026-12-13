# A parent's experience and the price of a pursuit

[Historical study · Use the original simulation to repeat these tests](EarlierStudies.md#reproduce-the-historical-runs)

A native development study on Lumenlife 8.0 Living Light, revision `c74969d580c4208f0c65eccb40f0236a6927bdf1`. The controller and ecology are unchanged on the reference paths. All interventions use copies. No simulation seed here is fresh confirmation.

## Reproduction

Run in the study checkout with PowerShell 7, Node.js 24, MSVC x64 14.44.35207 and Windows SDK 10.0.26100.0. The compiler uses C11, optimisation and strict floating point. Each process owns its native contexts. The field executable requests below-normal process priority. The run used three workers.

```powershell
./Scripts/BuildCore.ps1 -Test
./Scripts/Wild.ps1 -CheckOnly
./Scripts/Hunt.ps1 -CheckOnly -Tag PilotCheck
./Tests/Balance/Run.ps1 -Smoke -Workers 1
./Tests/Balance/Run.ps1 -Workers 3
./Tests/Balance/Run.ps1 -Phase Analyse
```

Run the commands from a checkout containing the [study tools](../Tests/Balance/) and [summary](Data/Balance/).

The default output is `Saved/Balance` or `Saved/Balance-smoke`. Smoke runs the decision exercise, mechanism checks and seas 71044 and 70020. Full runs require the archived 6.0, 7.0 and 7.1 CSVs. Individual phases are Credit, Field and Follow, then Analyse on the same output directory. No Unreal launch, player saves, downloads or external services are needed.

The preparation script copies the native C code, bridge headers and selected test sources into the output folder. It requires each instrumentation anchor exactly once. It does not edit the original files. On a new revision, inspect changed anchors and the expected reference data before interpreting differences. Keep this harness out of the runtime. It uses fixed bounds and expensive paired copies and is specific to the stated durations.

## Field design and measurement

**Main sample.** All 48 historical seeds 71001–71048 were observed for 57,600 ticks, one hour each. A second world advanced independently with collection switched off. We compared the entire native contexts at minutes 30 and 60 and checked the world and tide hashes against the archived field rows. All 96 checkpoints and the archived adult opportunity counts agreed. Four extinctions led to new eras. The sample includes quiet, crowded and reseeding seas. A six-second continuation supplies endpoint follow-up only.

**Contact.** Keep the historical detector. For every directed drain record the energy removed, its converted value and its actual credit after the cap. Subtract the reverse removal by the same partner at the same tick to get the direct balance. The two animals' combined balance cannot exceed zero. A later exchange is separate. The ledger checks all living and dying bodies at each tick against locomotion and upkeep, light, non-drain food, credited and lost energy, gifts and the 48-unit cost of budding. The largest single-tick discrepancy was under 0.000015. The checks cover one-way, reciprocal, capped, fatal and crowded contacts.

At 15,830 paid pursuit ticks, copy the preceding state. Block drains only for this pair in either direction for one tick after their ordinary eligibility tests. Compare both bodies six seconds after contact against the observed path. Later contacts, including immediate retries, are allowed. At 6,158 contacts the pursuer lost more than it received. A one-tick omission changed its mean remaining energy six seconds later by very little. This estimates the consequence of allowing the exchange, without establishing whether taking a different route would have helped.

For the facing comparison use positions and headings after movement and before the first contact push of that tick. Among paid events with pursuer cosine at least 0.5, compare target cosine at most −0.5 with at least 0.5. The mean net difference was +0.80 [0.53, 1.07] in favour of the target facing away. This association can include differences in bodies, position and contact readiness.

**Approach.** Follow the native course ID and start tick. Qualify after movement when its duration is ≥18 ticks, the gap has shrunk by >20 units and the target has been observed moving outward at least twice. End the first time either body reaches the pair's contact routine after qualification, the tracked course changes, a participant vanishes, six seconds elapse after qualification or the hour ends. Track breaks observed before contact take precedence. A widening break uses an increase of over one unit since the preceding observed tick. The six reasons are touch, widening break, other break, death, timeout and administrative censoring, numbered 1–6.

The contact test can fire without an exchange. The historical detector can still score after this observer's first touch or after a timeout, and contact pushes can alter distances within the tick. Of 138,213 courses, 27,304 ended at touch and 12,449 linked to a paid pursuit at that touch. **Do not treat all unmatched pursuits as failures.** The two views have different denominators. A course is an observed trajectory, never a diagnosis of intent.

Raw episode files include both IDs and era. Join to the seed's life table for ancestry, traits and residence. Initial energy is the end of the tick before the tracked course started. Both endpoint and six-second flows are cumulative from that initial point. Costs include actual modifiers to upkeep and movement. Light is separate. Flow entries include all partners, so recover third-party detail by joining directed drains on tick and IDs. A death freezes the ledger at terminal energy. The remaining-energy statistic assigns zero to a dead subject even when it had reserves at the age limit.

**Adults.** At ten-second boundaries before the end, reuse the 7.1 ready-adult and visible-neighbour sampler. Freeze weight updates on both six-second copies and reset just the focal recurrent, motor and hand weights on one. Keep memory, fatigue, body, initial exploration state and nearby animals. Of 16,179 opportunities, the two copies yielded 155 and 140 paid pursuits. The sea-weighted difference was +0.092 percentage points [−0.107, +0.283]. Current weights ended with 0.30 less energy [−0.44, −0.16] on average. These are conditional short encounters.

## Birth experiment

Take the first bud in each minute containing one, using serial order to break ties. No enrolment by eventual survival. Compute the second set of starting weights using the identical mutation draws and the parent's starting policy without its own acquired change. Restore the random state before the ordinary birth. The usual path is unchanged. Just after admission, change the child's initial and working recurrent, motor and hand weights on the alternative. Retain the body, age, parent, surroundings and older inherited changes. The difference includes any contributions of reinforcement and imitation in those parental weights. It does not transfer an experience tape. Both copies learn normally. The frozen-parent check requires identical initial contexts and paired endpoints.

Read only the focal child's credited solo, joint and scavenged food, remaining energy, survival and buds. Count food and births through death. Initial draws match. Paths can later consume random values in a different order. These experiments measure an immediate parental contribution under the existing rules. A population-wide removal across generations would answer a different question.

The initial 48-sea, one-hour sample yielded 2,863 pairs. The usual child absorbed 1.26 more food by 30 seconds [0.16, 2.36], with five more deaths and three fewer births in the pooled counts. A second sample used the historical wild development range 70001–70064 except 70025 and 70063. First we used the original 12 minutes, following 725 births for 30 and 120 seconds. The food differences were −0.25 [−1.96, 1.45] and +0.51 [−4.11, 5.35].

We then matched the first sample's duration. In the same 62 seas over a full hour, the 3,701 pairs gave +0.53 food [−0.19, 1.22] at 30 seconds and +1.60 [−0.82, 4.07] at 120. At 120 seconds the usual child retained 1.32 more energy [0.03, 2.65] but had no clear survival or reproductive advantage. The original 725 pairs are inside the 3,701. All original 12-minute birth and check records matched the extended prefixes. We sampled 6,564 distinct births across 110 one-hour seas. Follow-up past the hour is used only to finish enrolled trials.

The first sample informed the follow-up and the shorter result prompted the duration match. The earlier-to-later change in 30-second food differences had opposite signs in these two samples and both intervals crossed zero. The apparent early benefit is not a reliable population-wide claim.

## Family comparisons

Eligible lives completed at least 60 seconds after entry and absorbed at least 30 energy from food and drains. Gifts are outside the diet. The main, broad and strict screens follow the Long Watch definitions. Overlap counts all ticks with ≥3 adults on both sides as a fraction of the full hour, including empty time. Adult intervals start 960 ticks after entry and end exclusively at death. An ancestry chain cannot cross an era. The main and strict screens had zero three-per-side occupancy. The broad screen found some occupancy in 42 seas. These retrospective screens are never available to a controller.

For each eligible parent–child pair, compare their absolute trait or diet gap with the average absolute gap from that parent to all eligible nonsibling peers in the child's sea, era, generation and modal habitat. Habitat uses ticks after movement, breaking ties in order from deep water to high ground. Require at least one peer. Across 31,064 matched pairs the average reduction in drain-share gap was 2.75 percentage points. This controls some shared opportunity, while genetic, environmental and social effects can still be entangled. Generation bands use completed lives only and can be incomplete at the end.

## Decision exercise

The laboratory repeated the historical cue, delay and A–B–A tests on 65001–65064, both mappings, 11 settings. All 16,384 reference rows for active, frozen, readout and long matched the archived probe. The remaining arms vary only action trace retention, hidden trace retention or the reward-driven action step. The original critic, retention toward birth, hand, imitation and random draws are unchanged.

| Setting | Action trace | Hidden trace | Step |
| --- | ---: | ---: | ---: |
| active, frozen, readout | 0.84 | 0.84 | 1 |
| long | 0.94 | 0.94 | 1 |
| hidden94 | 0.84 | 0.94 | 1 |
| action94 | 0.94 | 0.84 | 1 |
| step63 | 0.84 | 0.84 | 0.628793 |
| scaled94 | 0.94 | 0.84 | 0.628793 |
| action88 | 0.88 | 0.84 | 1 |
| step88 | 0.84 | 0.84 | 0.875388 |
| scaled88 | 0.88 | 0.84 | 0.875388 |

Delay and memory accuracy use the last 128 decisions. The reversal columns use the entire second and third 64-decision phases. Update size averages the absolute motor-weight change per decision over all 256 steps across the three delay settings and includes the ordinary pull toward birth weights. The scaled 0.88 action arm gained 1.56 percentage points at delay eight but lost 2.92 on return. No new arm cleared the screen of a two-point gain at eight and no greater than two-point loss at two, in reversal or on return.

## Reading the files

Whole seeds have equal weight. Average mirrors or repeated opportunities within each sea, then resample those paired differences with replacement 10,000 times. The percentile endpoints are sorted draws 250 and 9,750, counting from one, with deterministic seed 90593. Event totals pool observations. Intervals are exploratory, with no correction for testing multiple outcomes. Sparse mortality counts need a dedicated paired analysis before any release decision.

- [Checks](Data/Balance/Checks.csv) and [follow-up checks](Data/Balance/FollowChecks.csv) give the seed manifests. The first 12 minutes of the 62-sea follow-up have historical wild hashes. The hour uses a fresh clean twin on the same seed.
- [Seas](Data/Balance/Seas.csv), [episodes](Data/Balance/Episodes.csv) and [examples](Data/Balance/Examples.csv) give counts, group means and four selected encounters. A blank group average has no observations. The fatal column indicates that the target died that tick, including any age-limit death.
- [Pairs](Data/Balance/Pairs.csv) and [comparisons](Data/Balance/Comparisons.csv) give paired totals and seed means. [Follow-up pairs](Data/Balance/FollowPairs.csv) and [their results](Data/Balance/Follow.csv) cover the additional seas. Survival and diet use fractions. The sign is usual minus modified. Heading, family and cohort rows use seas as their count.
- [Timing](Data/Balance/BirthWindows.csv) and [contrasts](Data/Balance/TimingContrast.csv) split the birth samples by simulation minute. These are post hoc checks. The later and earlier children are different individuals.
- [Family](Data/Balance/Family.csv), [roles](Data/Balance/Roles.csv) and [cohorts](Data/Balance/Cohorts.csv) report ancestry and dietary patterns. Shared habitat does not imply membership in a distinct population.
- [Learning detail](Data/Balance/LearningSeeds.csv) and [comparisons](Data/Balance/Learning.csv) use percentage points except for update size. All effects are relative to active.

Only the summaries and reproducible harness belong in version control. Generated executables, scratch engine copies and the full trajectory logs stay outside it.
