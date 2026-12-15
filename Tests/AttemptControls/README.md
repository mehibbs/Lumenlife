# Where one attempt ends

In Working Shore Sea 71003, #140 was already holding reed #99 when it first moved light #26 at tick 12,378. The shaft moved the same light on **59 consecutive ticks**, through 12,436. The holder made ten hand decisions on those ticks and ate that light once, at 12,437. The grip began at 11,868 and ended at 12,492.

## Three boundaries

1. **Grip.** A pickup starts the grip. Release ends it, including release through strain or death. Keep the run, rule, seed, era, holder serial and birth, reed slot and birth, and pickup tick together. Compaction can change the holder’s array position.
2. **Light encounter.** The first witnessed displacement of a single light by that grip opens the observation. Match the light by slot, birth and allocation generation. It must already be alive at the preceding completed tick. Count its later moves within the following 96 ticks, including after pauses in motion, in the same encounter. The window stays anchored to the first move. A second light can have its own row during the same grip. Reaching the time limit alone never creates another attempt.
3. **Separate opportunity.** For the strict comparison require the same life, a witnessed release, a decision starting empty-handed, a later pickup, a different light and non-overlapping follow-up intervals. Both intervals must be complete and unambiguous. Check the habitat and starting gap separately when comparing the opportunities. Passing this screen does not establish similar difficulty or identify the animal’s aim.

These controls count observed movements. They do not estimate a success rate over every chance to act. A separately sampled free hand or a near miss has no invented displacement. The [reader](Attempts.h) uses one continuous replay at a time and checks at most 256 distinct keys. A missing prior light excludes the onset. A gap, era change, lost light record or unresolved contact with uncertain identity withholds the association. A later displacement by another grip also withholds the earlier association. A factual meal after several pushes cannot identify the effect of any one push.

## What the holder gained or spent

The gap is the distance between the holder and light centres minus the feeding radius at the completed tick before the first move. Positive gaps are outside reach. Habitat uses the [native height bands](../../LumenCore/Core/reed_contact.h) at the light. The free-hand example has a starting sample at 9,404 and no push.

For a first move at tick T, compare energy at T−1 with energy at T+96. That interval includes **97 debits** for a living holder, the move tick and 96 further ticks. Death gives zero final energy. Net change is final energy minus initial energy. Pressure and carrying charges already reduced energy during movement, including on the release tick. The two effort columns below describe the whole interval, including later grasps. Subtracting them again would charge twice.

| Sea and holder | Completed ticks | Light | Gap | Pushes | Target intake | Net change | Grip effort | Carry effort |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 71003 #140 | 12,377–12,474 | 26 | 11.7496 | 59 | 12.9619 | +22.8984 | 0.030961 | 0.176317 |
| 709 #104, free at start | 9,404–9,501 | 169 | 6.8543 | 0 | 0 | +22.5964 | 0.001848 | 0.010647 |
| 709 #104, reed #139 | 9,620–9,717 | 304 | 18.1719 | 1 | 0 | +13.2808 | 0.007402 | 0.076180 |
| 709 #104, reed #136 | 10,063–10,160 | 199 | 16.7678 | 26 | 13.5639 | +11.6392 | 0.006296 | 0.168457 |

* **Unrelated meals.** #140 absorbed 25.9238 from two single lights during its interval. In Sea 709, #104 had no reachable free reed at 9,404. Its next decision came at 9,406. Light #169 stayed uneaten, yet other lights supplied 25.4066. At 9,621, #104 moved #304 once. It released the reed at 9,622, had a free-hand decision at 9,628 and absorbed 15.7284 from a different single light during that interval.
* **Fresh grip.** #104 picked up #136 at 10,062, moved #199 from 10,064 through 10,089, released at 10,090 and ate #199 at 10,095. In the measured interval just that grip accounted for 27 charged ticks, 0.002410 pressure and 0.085560 carrying effort. Both held examples began in the same habitat band, above 32 units of relief.
* **Failure and return.** In Sea 71003, #120 moved #262 in two runs totalling 41 pushes starting at 10,942. No meal followed for that light within the window. Net change was −4.2936. After release at 11,048 and a free-hand decision at 11,054, a different grip began at 11,150. Two moves of #288 starting at 11,449 preceded intake at 11,453. Net change was +2.1948. Both starts were in shallow water. Other activity separated them.
* **Duplicate credit.** In Sea 71003, #71 released #31 at 8,407 and picked it up again at 8,413. Both grips moved light #201. Only one meal occurred, at 8,422. The second movement interrupted the earlier observation. The same light cannot qualify as a fresh opportunity for the strict comparison.

## A different eater after one movement

In Sea 71002, #61 held reed #93 and moved light #159 on five successive ticks, 6,239–6,243. The light was born at 4,877 and was generation 4 in its slot. At 6,244, #56 absorbed 11.6662 energy from it. We copied the completed state at 6,243 and reversed **only the fifth displacement**. All bytes then matched a copy with that slot restored directly from 6,242. On this path #61 absorbed 11.4999 at 6,244. At #61’s feeding position on the reversed path, the original position was inside reach and the moved position was outside.

This comparison isolates the last movement in the series. The holder’s net change from 6,238 to 6,335 was +19.8473 on the observed path, including other meals. It cannot be assigned to the target light, which another Lume ate. In the reports, a zero release tick means no release was observed through the end of the replay. Release and free-decision times can come from a longer replay than the energy interval.

## Reproduce

Run `./Tests/AttemptControls/Run.ps1` with the [native Windows tools](../../Notes/Build.md#build-on-windows). The script adds a read-only probe to an ignored copy of the bridge. It recomputes each actor’s two costs from grip pressure, power and link count **before** release or link updates and checks the reported effort samples. The [tests](Controls.c) verify the [archived ordinary and Working Shore controls](../../Notes/Data/10.0/Field/Field.csv) at 11,520 in Sea 71003. They repeat the trajectories in Seas 71003 and 709 without recording. The constructed one-tick checks isolate pressure at the pickup threshold, a held miss, a release and death. None of these checks establishes learning or deliberate reuse.
