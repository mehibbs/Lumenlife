# What survived a second lesson?

[Historical study · Use the original simulation to repeat these tests](EarlierStudies.md#reproduce-the-historical-runs)

**A juvenile can copy a turn, then later become a teacher. The measured effect of one early lesson on the next recipient's movement was tiny.** These are exploratory tests of the existing 8.0 wild controller in 24 previously studied seas, using the first half hour of each. The field histories total 12 simulated hours. Copies and repeated checks are excluded from that total.

In Sea 71002 at tick 3,462, Ode #49 copied Gio #22. Gio died 24 ticks later, just 1.5 seconds. Ode's next part in this story was as the teacher. At tick 4,474 a gain recorded Ode's movements. Three ticks later Vika #52 selected that example. The three belonged to different founding lines. Holding Ode's subsequent experiences fixed, omitting the first lesson changed Vika's turn from +0.606367 to +0.606375 through the displayed turning component. Both versions reached food on two of eight solo courses. We chose this example after reviewing the data. The names are local to this sea.

## One decision at a time

The reference worlds recorded 33,485 accepted demonstrations. A juvenile bud copied someone other than its own parent 21,461 times. We took the first such event in each consecutive 30-second window, including all eras and keeping later deaths. Of 1,440 windows, 136 had no eligible event. This left **1,304 matched decisions involving 1,264 distinct pupils**. Teacher and pupil came from different founder lines in 360 samples. We counted repeated pupils within the same sea together for uncertainty.

The experiment started from the complete state one tick before each selected decision. All five copies used the same choice of teacher, incoming memory and motor exploration draws at that decision. They could diverge after that. Each intervention applied to the selected pupil once.

| Comparison with the ordinary copy | Actual turn sign changed | Food, ordinary minus altered over six seconds | 95% interval |
| --- | ---: | ---: | ---: |
| Omit the motor and grip imitation writes | 13 / 1,304 | +0.059 | −0.169 to +0.271 |
| Reflect the demonstrated turn only | 30 / 1,304 | −0.029 | −0.266 to +0.199 |
| Mask direct light reception | 76 / 1,304 | −0.120 | −0.338 to +0.094 |
| Swap the two light bands and reverse the signed neighbour input | 103 / 1,304 | −0.016 | −0.194 to +0.158 |

Direct reception uses inputs 12, 13 and 27. The test changes those values after sensing. It preserves the physical emissions, their costs, visibility, the surrounding trail, and the teacher's displayed actions at the start of the intervention. The inputs can include other neighbours. In 1,303 decisions at least one input was nonzero. In the remaining decision a mask was required to leave the full context byte-identical, including any signed zero. The lesson omission leaves routine reinforcement, teacher selection, records and consumed draws intact.

For example, at tick 8,429 in Sea 71001, Neri #69 copied Kenji #64. Neri's sampled turn was −0.14047 in the ordinary copy, −0.13575 with imitation omitted and +0.03085 with direct light masked. This gives evidence of a response to the local light inputs. It cannot tell us whether Kenji sent a message. A turn sign can flip close to zero. The mean absolute change in turn preference before exploration was 0.07571 under the mask, compared with 0.01857 under omission of the lesson.

Food includes single lights, shared pearls and remains, excluding drains and gifts. We count from the selected tick through the tick 96 steps later. We retain food accrued before death and record zero remaining energy after death. In the ordinary copy 44 teachers and one focal pupil were absent at the later check.

## Unaided performance

Immediately after the decision and six simulated seconds later, we took the surviving pupil's motor and recurrent policies into an isolated food test. We retained physical genes, set energy to 60 and reset incoming memory, movement, signalling activation, fatigue, trails and experience. The test had no other animal, shoulder-to-shoulder task, teacher, frond or further weight updates. One light lay 70 units away at one of eight bearings in open water, ±18°, ±36°, ±54° and ±72°. Each mirrored pair shared exploration draws across all variants. Every trial ended with the first meal or after three seconds. The delayed policies can include intervening lessons and different trajectories. This assay tests one immediate movement tendency and a simple foraging task.

Across 1,302 pairs alive on both paths at six seconds, retaining the lesson increased agreement of the first sampled turn with the original teacher's turn sign by **0.259 percentage points** [0.106, 0.426]. Both versions were near 51%. Ordinary pupils reached food in 20.02% of trials versus 20.07% with imitation omitted, a difference of **−0.045 percentage points** [−0.202, +0.111]. A detectable directional bias did not establish a useful route or a general skill. At time zero all 1,304 matched pupils were available.

[Effects by comparison](Data/Culture/Effects.csv) · [Per-sea results](Data/Culture/BySeed.csv) · [Selected examples](Data/Culture/Examples.csv) · [Sample coverage](Data/Culture/Seas.csv)

## When the pupil becomes a teacher

The first survey counted the next occasion within two minutes on which the sampled pupil supplied an accepted demonstration to a bud outside the two original founding lines. We required a full two minutes of observation, kept early deaths in the denominator and never linked eras. This left 1,208 opportunities. There were 111 links, including five duplicate second events reached from different earlier lessons. For the follow-up we retained the earliest eligible sampled lesson per distinct second event.

Of **106 distinct second lessons in 22 seas**, 52 involved three different founding lines and 28 occurred after the first teacher had died. The middle pupil had earned a new demonstration after the initial lesson in all 106 cases. Two seas had no qualifying second event.

**Free replay.** Omit the initial lesson and let the world run again until the original second tick. The middle animal was present in 104 cases. The final pupil's numerical ID was present in 83. Just 16 of those still matched the original child's birth tick, parent, inherited weights and measured body and signal traits. In one case the same pupil selected the same middle teacher at exactly the original tick. An altered birth can reuse a serial number. Other meetings may occur at different times. This strict check measures whether the original scene is still available.

**Fixed experience.** In a separate replay we held the middle animal's incoming sensory history, material conditions, rewards, teacher opportunities and random draws to their observed values. Even the two sensory inputs reporting previous motor values stayed factual. We recomputed its recurrent state, training, motor and grip decisions three ways, keeping, omitting or reflecting the first lesson. The intact duplicate had to reproduce the ordinary hidden and action weights, grip, motor outputs and random state. The last pupil then encountered the original scene with **only the teacher's displayed turn** replaced by the recomputed value. All other demonstration components stayed factual.

| Result in the controlled replay | Ordinary vs omitting the first lesson |
| --- | ---: |
| Mean absolute change in the turn subsequently shown | 0.010173 [0.007742, 0.012858] |
| Signs changed among the middle animals' displayed turns | 1 / 106 |
| Mean absolute change in the last pupil's actual turn | 0.000366 [0.000247, 0.000506] |
| Last pupils whose actual turn changed sign | 0 / 106 |
| Last pupils whose immediate solo food hit count changed | 0 / 106 |

Reflecting the first shown turn also produced no sign change in the final pupil and no change in its solo hit count. Directly omitting the second lesson changed one final turn sign and two solo hit counts. When this final imitation was disabled, changing the displayed turn had to leave the complete state identical. The transmitted numerical change can matter in a particular trajectory, and the absence of changed hit counts here does not prove a zero effect elsewhere. This follow-up concerns only one component of one demonstration. Repeated practice, route copying and group traditions are outside its scope.

[All retained chains](Data/Culture/Chains.csv) · [Coverage by sea](Data/Culture/ChainSeas.csv) · [Paired effects](Data/Culture/ChainEffects.csv)

## Reproduce the experiment

The baseline was v8.0 at `c74969d580c4208f0c65eccb40f0236a6927bdf1`. Run from the checkout root with PowerShell 7, Node.js 24, MSVC x64 14.44 and Windows SDK 10.0.26100.0. The runner uses strict floating point and generates instrumented copies only inside its output folder.

```powershell
./Tests/Culture/Run.ps1 -Smoke
./Tests/Culture/Run.ps1 -Workers 2
./Tests/Culture/Run.ps1 -AnalyseOnly
```

Smoke uses only 71001 and writes to `Saved/Culture-smoke`. The full run uses 71001–71024 under `Saved/Culture`, with one independent native process per seed and at most two concurrent workers. Use `-RelayOnly` to rerun the second pass from completed first-pass files under the same output folder. The initial no-op and reference copies compare complete contexts after each selected decision. We also compare their two hashes 96 ticks later. The clean reference and independently stepped twin compare complete contexts every 30 seconds. Both passes verify the archived half-hour world and tide hashes. Checks in the second pass include matching the original second tick.

The CSV files give fractions for rates, absolute changes for `absolutePreferenceChange`, `shownChange` and `turnChange`, and ordinary minus altered results for directional differences. A flip indicator uses positive versus nonpositive. In the first-pass effects, absolute differences and flip rates are shown against zero. `after0` and `after6` are the isolated assays. The bits columns encode which of the eight sampled first turns were positive. Solo results require availability on both sides. A zero in a death or follow-on tick column means no such observed event before the relevant cutoff.

We average within each sea and resample contributing whole seas 10,000 times with replacement. The tables give the 250th and 9,750th sorted draws. Counts pool observations. The intervals are descriptive and unadjusted for multiple comparisons. A constant sample of zero generates zero percentile endpoints, which cannot bound the true probability of a rare outcome. The two-step comparison was chosen following the initial survey. These data cannot establish intentional signalling, the evolution of teaching or a sustained culture.
