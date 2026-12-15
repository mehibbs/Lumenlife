# Did the Lumes learn to build?

**5.0 establishes that moving a frond can help a neighbour. Whether training improves that behaviour remains open.** Every one of 48 worlds produced useful placements with ordinary learning. All 48 did so again when the new grip and steering weights were held fixed. The existing recurrent brain kept learning in every run.

## A moment we can check

At tick 8,115 in Opal Deep, Vika (65, generation 6) used shade from a frond Nao (51) had placed earlier. Vika joined frond 41 to the structure at tick 8,751 and repositioned it at 8,769. Vika died at tick 8,929. The shelter visit of Vika’s child Alea (73, generation 7) qualified at tick 8,941. The difference is 0.75 simulated seconds. See the [encounter trace](Data/5.0/Encounter.csv) and [event assertions](../Tests/Encounter.c). The site then had four linked pieces, two contributing makers and two beneficiaries. **Vika played both roles.**

The test copies the whole world at tick 8,940. For one tick, one copy keeps the normal shade rules and the other allows shade only from unplaced fronds. Alea ends the tick with **77.540596 versus 77.532623 energy**. Her position, heading, motor outputs, hand policy, frond geometry and links match. The difference covers all moved shade. The placement observer credits **0.005104 energy** specifically to frond 41, after allowing for its previous position and competing cover. That individual tick is part of a longer visit.

A separate copy suppresses the site detector. All bodies, rewards, neural weights and physical materials match at the trigger and at one-second checks for another minute. The camera milestone has no reward of its own. The energy saved during movement matters through the ordinary survival reward.

## Paired worlds

Each seed from 3001 to 3048 runs for twelve simulated minutes, or 11,520 ticks. All seven conditions branch from identical bytes just before the fronds appear. Later choices, births and random draws can diverge. Every world has equal weight, including those that reseed. Opal Deep (306) is in the [raw data](Data/Study5.csv) as a separate demonstration. Its ordinary site appeared at 9 min 19 s, and its frozen-hand site appeared at 11 min 15 s.

| Hand or physics condition | Useful placements | Uses | Uses by others | Energy saved | Final population | Worlds with sites | Reseeded |
|---|---:|---:|---:|---:|---:|---:|---:|
| Ordinary 5.0 | 166.15 | 364.06 | 189.85 | 62.01 | 29.48 | 37/48 | 4/48 |
| Frozen hand weights | 174.17 | 377.19 | 193.48 | 65.19 | 27.40 | 35/48 | 4/48 |
| No retention of hand changes | 156.38 | 341.25 | 174.58 | 59.35 | 26.25 | 36/48 | 3/48 |
| No grip imitation | 158.56 | 358.13 | 187.98 | 61.25 | 29.96 | 39/48 | 3/48 |
| Lifetime reinforcement alone | 153.10 | 336.63 | 169.73 | 58.83 | 25.23 | 35/48 | 4/48 |
| Grip disabled | 0 | 0 | 0 | 0 | 31.75 | 0/48 | 6/48 |
| Shade from unplaced fronds only | 0 | 0 | 0 | 0 | 26.52 | 0/48 | 5/48 |

The first five numeric columns are means per world. Gross incremental energy saved excludes hauling and grip costs. The no-grip condition removes those costs too. With shade limited to unplaced fronds, Lumes still made an average of 287.98 placements. A lack of credited uses in that condition checks the observer's definition. It cannot establish a population advantage.

### How much might training help?

| Ordinary minus frozen | Mean difference | Paired 95% bootstrap interval | Higher / lower / tied seeds |
|---|---:|---:|---:|
| Useful placements | −8.02 | −32.96 to +16.81 | 23 / 25 / 0 |
| Uses | −13.13 | −72.71 to +47.04 | 24 / 24 / 0 |
| Uses by others | −3.63 | −40.13 to +32.81 | 26 / 22 / 0 |
| Energy saved | −3.19 | −13.63 to +7.15 | 23 / 25 / 0 |
| Final population | +2.08 | −2.04 to +6.38 | 27 / 20 / 1 |
| Site occurrence | +4.17 percentage points | −8.33 to +16.67 | 6 / 4 / 38 |
| Energy saved per 1,000 creature-seconds with fronds | −0.23 | −0.89 to +0.42 | 26 / 22 / 0 |

All of these intervals include zero. In 31 seeds both versions reached a site. Six reached one only with normal training, four only with frozen hands and seven in neither condition. The counts alone cannot identify intent, communication, planning or a learned tradition.

These are exploratory estimates on familiar development seeds. The runner draws 10,000 samples of 48 matched seeds with replacement, using the same indices for every measure. It reports percentile intervals and a paired t interval as a cross-check. These are individual intervals across worlds, with no adjustment for multiple comparisons.

## What the tests change

- **Hand learning.** Three continuous outputs share ten activations from the existing brain. One supplies grip and two adjust turning and pace near materials. The ordinary temporal-difference signal updates the hand weights. The frozen condition keeps the sampled movements, local input, physical variation and base brain. It disables weight updates and grip imitation in the hand policy.
- **Inheritance.** The ordinary child receives mutated physical traits and 60% of a parent's hand-weight change before clipping. Removing retention leaves the mutated starting policy. Removing imitation leaves the main brain's usual lessons. The lifetime-only condition removes both paths for the hand weights.
- **Mechanism checks.** Reversing a controlled temporal-difference signal with identical observations, memory and exploration draws changed Alea's sampled grip from 0.605572 to 0.638208. Frozen weights stayed identical. Matching two hypothetical offspring by identity kept their physical mutations equal while the inherited hand component varied exactly as expected.
- **Observation.** A qualifying use requires at least 0.056 incremental energy saved during a visit. A placement is counted as useful once, even when several visits qualify. A shared use credits a different individual from the maker. A site needs at least three connected pieces, two contributing makers and two distinct beneficiaries (each different from the mover of that piece), a generation difference, separated visits, sufficient joint savings and no current hauling. See [the physical rules](../LumenCore/Core/materials.h) for the exact criteria. Zero in an event-tick column means the event was absent by the cutoff.

## Reproduce on Windows

From the project root, use PowerShell with the Visual Studio C++ tools and Windows SDK installed. The reference used MSVC 14.44.35207, SDK 10.0.26100.0, C11, optimisation enabled and strict floating point.

```powershell
.\Scripts\Study.ps1 -CheckOnly
.\Scripts\Study.ps1
.\Scripts\Study.ps1 -ReportOnly
```

The first command runs the local tests. The second rebuilds [the study](../Tests/Study.c), runs the checks and all 343 trials, writes `Saved\Study5\Study5.csv` and compares the rows with the archived results. The third calculates the tables from the archive without compiling. The ordinary Opal Deep world hash is **1333769794** at tick 8,941 and **1634034152** at 11,520. End hashes include experiment flags. Compare hashes within the same condition.
