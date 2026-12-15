# Lumenlife 6.0 · What Zora kept

**Windows implementation and research findings, 13 December 2026.** Open **Watch Zora.cmd** in the packaged folder. Press **X** for the comparison, **3** for twelve seconds and **4** for one minute. **V** switches to a 3D replay. **R** replays the approach and pauses at the decision. Press **Space** to continue. Use **Z** to review other lessons in any running world.

## The encounter

At tick 6,067 in Opal Deep, Hal (#48, founding line 28) took energy from Zora (#61, founding line 15). Hal gained 5.74583 energy. Three ticks later, at 06:19.375, Zora selected the movement Hal had shown at that drain. She had previously copied Quill, her parent, at tick 5,968. This was her second imitation update.

With one lesson omitted, **the first difference in preference, actual controls, position and energy was at tick 6,070**. The turn preference changed from −0.325869 to −0.308036. Both copies had the same incoming memory, 32 inputs, local material observations and exploration. The positive noise term (+0.663569 before saturation) made the actual turns positive. The material controller also adjusted pace and steering.

| Control at 6,070 | Inherited preference | Current preference | Preference without lesson | Actual | Simulation on a copy |
| --- | ---: | ---: | ---: | ---: | ---: |
| Turn | −0.4012 | −0.3259 | −0.3080 | +0.3245 | +0.3408 |
| Pace | +0.9024 | +0.8972 | +0.8981 | +0.8753 | +0.8759 |
| Contact | +0.5618 | +0.5437 | +0.5399 | +0.4446 | +0.4399 |
| Light | −0.5749 | −0.4384 | −0.4346 | −0.4462 | −0.4424 |
| Grip | +0.2621 | +0.2508 | +0.2538 | +0.0762 | +0.0794 |

| Elapsed | Recorded food | Food on copy | Recorded energy | Energy on copy |
| --- | ---: | ---: | ---: | ---: |
| 3 seconds | 0 | 0 | 44.81 | 44.81 |
| 6.75 seconds, Hal dies | 30 | 0 | 72.90 | 42.96 |
| 12 seconds | 45 | 30 | 84.97 | 69.83 |
| 60 seconds | 90 | 90 | 38.43 | 57.74 |

Zora reached two solo meals at ticks 6,175 and 6,176. The first meal on the copy arrived at 6,179. At twelve seconds the movement-only omission reproduced the one-meal deficit. Omitting grip alone preserved the three meals. The first position change with grip alone appeared at 6,318. Replacing the example with a previous similar drain by #49 at 5,048 also produced 30 food energy at twelve seconds.

A birth on the original path at 6,396 changed the random stream. Later differences include the time of reproduction, gifts and drains. Both Zoras were alive at 7,030. Neither received another lesson in that minute. The recorded Zora lived through 8,847. Her later death and the shelter that followed belong to the original history. No downstream event establishes a learned tradition.

**What persisted on a clean shore?** At 6,070, 6,178, 6,262 and 7,030 the two sets of learned movement weights were evaluated in the same fresh body with 16 food bearings, common noise, no objects, no teacher and cleared memory, previous motors and trails. At Hal's death the mean absolute turn preference gap was 0.04283. None of the 64 matched sampled turns switched sign. This is a small single-decision diagnostic. Earlier experience and differing meals can explain later preferences too.

## Reference and integrity

The experiments use the Civilisation simulation. The corresponding public reference is [documented in the manifest](Data/6.0/Manifest.json). To compare the simulation code, run `git diff v5.0 v6.0 -- LumenCore/Core`.

* **A · Verified.** The clean build and final C core passed Check, Coast, Origins, History, Materials, Encounter, the 48-world survey and all 343 rows of Study5. The two-hour run reached 115,200 ticks. Common 4.1/5.0 state agreed through 4,139, followed by 192 fronds. Native reference parity used the **4.1** layout, with 120/120 snapshots matching engine-3.wasm. The full 4.1 Opal CSV matched, including Quill and Goldie at 6,226, 6,229, 7,119 and 7,129. See [the Civilisation study](Study5.md) for the earlier comparison.
* **B · Implemented.** Independent plain execution and an instrumented no-op matched on every tick from 5,921 through 7,030. At 6,069 the complete context and observer were copied again before the fork. The regression checks terrain, seed, pioneer, rule bit, materials, random state, neural traces and LLHistory by byte comparison. World hashes at 6,069 and 6,070 are 3911565991 and 320586941. The omitted action rows and grip write preserve selection, teaching records and ordinary learning. The lifetime Hal control collapses to this single omission. The test starts before Zora's birth, checks every Hal selection in the omitted branch and verifies his death. The parent control has its own 60-second window. The swap changes only the displayed example for the selected update. The donor is listed separately in Matched.csv.
* **C · Piloted.** Ten cells, 32 sensors, four controls, 630 trainable controller weights and a separate 66-weight hand policy in the game. Decisions every 6/16 s. Actor and recurrent trace half-lives 1.49 s at 0.84 and 4.20 s at 0.94. The critic keeps discount 0.96 and trace 0.67. The palm stays at 0.84. No tested variant cleared both gates.
* **D · Piloted.** Clean mirrored demonstrations, two links, personal learning without imitation, reception masks and a pulse permutation. No demonstrated unaided transfer. The learner in ordinary play still copies an eligible adult's last displayed controls.
* **E · Implemented for observed lessons.** Inspector, world journal, family and first-shore access. Exact 3D replays, aligned maps, first movement, later exposure counts, parent and previous teacher, four saved bookmarks. During rewind the available records and subsequent observations stop at the viewed tick. The menu draws up to 24 entries from current history and pins. A record can disappear earlier than five minutes in a busy world. Exposure totals cover all events in each replay. Map context is limited to 24 nearby markers. No automatic discovery of unnamed habits, independent multi-generation place comparison or five-person usability study yet.
* **F · Deferred.** Structural evolution, new sensing and prediction heads, ecological scarcity experiments and a new random-stream design remain separate research work. The existing fronds, grip inheritance, moisture, wear, shelter and shade are retained. No new tool or cultural inference was added.

## Evidence and release decision

The practical measure is energy actually credited from solo and paired food per 100 creature-seconds. Other energy transfers are excluded. Each seed has equal weight. Intervals below resample whole paired seeds 10,000 times. The 32-seed pilot is exploratory. The 128 confirmation seeds remain unused.

| Native trial | Result | Paired 95% interval for difference |
| --- | --- | --- |
| 64 development worlds, ten minutes | Active 65.52 vs all lifetime writes frozen 64.43 | −1.45 to +3.75 |
| Same worlds | Readout 66.36 vs active 65.52 | −1.79 to +3.47 |
| 32 pilot worlds, ten minutes | Longer trace 62.40 vs active 67.03 | −8.75 to −0.55 |
| Same worlds, births | Longer trace 41.47 vs active 58.38 | −27.09 to −6.97 |
| Mirrored patch switch, 48 seconds | Longer trace 58.16 vs active 53.58 per original participant | +0.68 to +8.97 |
| Same switch | Longer trace 58.16 vs frozen at switch 54.13 | +0.93 to +7.32 |

**Keep Civilisation learning in the public game.** The longer trace gained 8.55% in the switch trial, below the 10% target. It also hurt unforced feeding and births, and persistent turns became more common. The alternative cap, normalisation, joint bounded variant and slow cells gave no clear everyday gain. No holdout was consumed to rescue a failing candidate. The active/frozen field difference remains uncertain.

The switch begins after 4,800 ordinary ticks and 768 common preparation ticks. Food moves from a 3:1 schedule to the opposite patch. Each half offers 192 opportunities with the same nominal energy per recipient. Counterbalance the side, reset poses, energy, held objects and pending reward at the switch, and keep learned state. All arms share one checkpoint per seed and orientation. Track the starting cohort only, including deaths in its denominator. Average the two orientations within each seed. Terrain itself is common to the arms and asymmetric. This is a combined foraging and survival challenge.

In the isolated laboratory, opposite mappings share the same seed. With eight intervening decisions, sampled accuracy over decisions 129–256 went from 54.03% to 57.45% under the longer trace. With two it went from 68.82% to 65.60%. Memory trials remained close to chance. Reversals use 64-decision phases, with recovery defined as the first six hits in a rolling eight. A zero recovery value means it was not reached in that phase. Accuracy counters cover the interval since the previous output row. Clipping and update counters are cumulative.

The social pilot uses a flat dry clearing with no persistent objects. A successful native adult route is reflected around the starting heading. A stationary pupil views up to eight intervals. The experimental turn bias uses observed heading change, approach and local object direction. It is bounded by 0.24 and decays with experience. The first five practice bouts allow the bias, then six run without it. The clean test has no demonstrator or bias. The side at the fourth interval is the choice. A second unrelated pupil sees the first pupil's recorded solo path. This is a simplified recording experiment, with no responsive partner. At each link the visible treatment changed the unaided side on **0/64** pairs. The first pupils also collected no food on the delayed test in this treatment. That floor limits the conclusion. Direct light, nearest pulse, trail, combined masking and a local pulse permutation each had a ten-minute feeding interval including zero. Neither communication nor cultural transfer is established.

## Engineering and performance

The World stays at 2,607,084 bytes. One body is 9,828 bytes. LLContext is 2,628,456 bytes and LLHistory 53,660 bytes. No added bytes per creature. Four pins and three temporary contexts with histories plus the two sampled paths use about 19 MiB. Reuse the plain verification buffer for 3D playback. No complete brain enters the render frame. The original 32-stamp rewind and site history remain independent.

Saves use `Worlds6`, `lumen-6`, schema 60001, reference or living-shore rules, the Civilisation policy, ten-cell mask, full native state and bookmark tick/sequence pairs. Resume reconstructs the world and pinned starting points from the seed in a candidate clock. It compares the whole canonical snapshot before swapping. Alternate outcomes are never saved as live worlds. The seven-day resume limit remains. Keep prior builds to read older saves.

Windows 11, Ryzen 7 7735HS, RTX 4070 Laptop GPU, MSVC 14.44.35207, Windows SDK 10.0.26100.0, C11 /O2 /fp:strict. Native p95 milliseconds per simulated second over two sets of 80 measurements from each initial state, 5.0 then 6.0, followed by reversed order.

| Population | 5.0 | 6.0 |
| --- | ---: | ---: |
| Typical, 18 | 0.486 | 0.578 |
| 128 | 3.478 | 3.432 |
| 256 | 7.121 | 6.974 |
| 256 clustered | 16.615 | 16.621 |

Shipping 1920 × 1080 offscreen with the moving camera and inspector, no sound or VSync. Each run used 90 warmup and 720 timed frames. The benchmark steps 1/60 s per frame, so the achieved simulation rate in this test is mean fps × requested speed / 60. All paired ticks and world hashes matched.

| Speed | 5.0 p95 ms | 6.0 p95 ms | 6.0 mean fps | 6.0 simulated ticks per wall second | Final world hash |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1× | 13.25 | 12.91 | 86.42 | 23.0 | 3485485009 |
| 3× | 27.62 | 20.05 | 86.64 | 69.3 | 295925096 |
| 10× | 16.32 | 16.76 | 87.46 | 233.2 | 3407914741 |

The small-population native p95 increase was about 19%, close to the proposed 20% limit. Frame times depend on power and background load. The unusually slow baseline 3× pass is retained. These timings cover ordinary play. Replay preparation deliberately pauses the living clock. Peak process memory, interactive save and seek latency, audio playback and physical input were not instrumented in these runs.

The packaged game completed 10 lesson, 31 hands-off and 22 Civilisation captures. Checks include a quiet world, a hidden future pin, hit testing, map and 3D paths, saving at 11,520, restoring an expired pin and following the restored world to 11,840 (hash 3286575373). The original 5.0 package used an isolated benchmark directory.

## Reproduce

Run from the project root in PowerShell 7. BuildCore -Test includes Replay. Trials write under Saved/Trials. The checked-in [data](Data/6.0) and [protocol](TrialProtocol.md) remain intact. The historical checks require the original trusted archive. Cost -Reference uses a frozen baseline copy under Saved/Reference with its Bridge, Source and Tests directories.

```powershell
./Scripts/BuildCore.ps1 -Test -Survey
./Scripts/Study.ps1
./Scripts/Continuity.ps1 -Archive41 C:\path\to\Lumenlife-4.1-Source.zip
./Scripts/Intelligence.ps1 -Test History41
./Scripts/Intelligence.ps1 -Test Field -Tag Baseline -First 60001 -Count 64 -Minutes 10 -Arms 'active,frozen,readout'
./Scripts/Intelligence.ps1 -Test Field -Tag Pilot
./Scripts/Intelligence.ps1 -Test Field -Tag Variants -Minutes 10 -Arms 'active,frozen,readout,norm,cap,bounded,slow,private'
./Scripts/Intelligence.ps1 -Test Field -Tag Signals -Minutes 10 -Arms 'active,frozen,readout,bands,pulse,trails,all,shuffle'
./Scripts/Intelligence.ps1 -Test Switch -Arms 'active,frozen,readout,long,longFrozen,norm,cap,bounded,slow'
./Scripts/Intelligence.ps1 -Test Probe
./Scripts/Intelligence.ps1 -Test Social
./Scripts/Intelligence.ps1 -Test Cost
node Tests/Paired.cjs
node Tests/Evidence.cjs
./Scripts/Verify6.ps1
node Scripts/Fieldbook.cjs
```

Outcomes.csv uses zero for no divergence or no recorded death by the sampled tick. Removed 1 omits motor imitation, 2 grip, 3 both. Decision.csv numbers axes in turn, pace, contact, light and grip order. Inputs.csv holds the same-input check. Isolated.csv records signed preferences and actual samples. Matched.csv supplies the swap donor. Contacts.csv retains native event codes, including the selection bookkeeping on edited copies. Paths.csv comes from the primary pair. Pilot, Baseline, Variants, Switch, Signals, Social and Probe hold raw outcomes. Intervals.csv gives paired mean differences, estimates, confidence limits and sign counts. Social uses the tick column for link number. All timing CSVs retain outliers.
