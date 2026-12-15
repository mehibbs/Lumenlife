# Lumenlife research notes

[Return to Lumenlife](../README.md) · [Neural controller](../LumenCore/Core/brain.h) · [Study data](Data/) · [Building the tests](Build.md)

**What would count as evidence that a Lume learned something?** A change in the weights is easy to measure. To find out whether it mattered, we need the same animal facing the same situation with a different learning history. To find out whether a new learning rule is worth keeping, we also need to know what happens to whole populations.

## One turn from input to motion

In Opal Deep, Hal takes energy from Zora at tick 6,067. The [energy gain](../LumenCore/Core/engine.c) stores his controls for up to two seconds. Zora is still young enough to imitate an adult. At tick 6,070 she selects Hal. The two animals come from different founding lines.

The [replay test](../Tests/Replay.c) keeps a checkpoint at 6,069. It checks a control against the uninterrupted simulation at **every tick from 5,921 through 7,030**. That checks the observer as well as the world. On a second copy, Zora still selects Hal and the lesson still appears in the history. We skip its movement and grip weight changes. This preserves the selection and its random draw.

Look at [Inputs.csv](Data/6.0/Inputs.csv) for the two rows labelled `noop` and `one` at each index. All 32 inputs, ten incoming memory values and eight local material measurements agree. The closest solo light is behind Zora along her forward axis (input 3 is −0.6400). The score associated with the nearest visible neighbour is −0.79 (input 15). Her alarm is 0.9448 (input 19).

Now read axis 0 in [Decision.csv](Data/6.0/Decision.csv).

| Stage of the turn | Lesson kept (`noop`) | Lesson omitted (`one`) |
| --- | ---: | ---: |
| Hal’s displayed turn | −0.7002 | −0.7002 |
| Zora’s birth policy on these inputs | −0.4012 | −0.4012 |
| Her current preference | −0.3259 | −0.3080 |
| Exploration added before saturation | +0.6636 | +0.6636 |
| Sampled turn | +0.3038 | +0.3217 |
| Turn after the hand policy | +0.3245 | +0.3408 |

The lesson pulls Zora’s preference towards Hal’s negative turn. **Both actual turns are positive.** The actor samples around the raw output and applies `sat(z) = z / √(1 + z²)`. Adding noise directly to the displayed preference would give the wrong answer. A separate controller then blends in a small steering adjustment near material.

What if only part of the lesson mattered? At twelve seconds, omitting motor imitation alone leaves two meals. Omitting grip imitation alone preserves all three. By one minute, both the original and the full omission have six meals. A birth at tick 6,396 changes which random draws the worlds consume. Later differences in energy also include the consequences of other encounters and reproduction.

[Replay the paths](Encounters.md#one-lesson-two-paths) · [All interventions](Data/6.0/Outcomes.csv) · [Detailed account](Intelligence6.md#the-encounter)

## How a decision changes the network

Follow [`move()`](../LumenCore/Core/engine.c) into [`decide()` and `respond()`](../LumenCore/Core/brain.h). A Lume has its own weights, memory, eligibility traces and exploration draws. Its decisions share the simulation’s random stream with other animals. The [hand policy](../LumenCore/Core/palm.h) has a separate stream.

| Component | Inputs | Outputs | Adjustable weights |
| --- | --- | --- | ---: |
| Recurrent layer | 32 input channels, including a constant, plus 10 previous memory values | 10 updated values | 420 |
| Actor | 32 channels plus 10 updated values | Turn, pace, contact, light | 168 |
| Critic | Same 42 values | Estimated future reward | 42 |
| Hand | 8 material measurements, energy, reach, strength, a constant and 10 updated values | Grip and two movement adjustments | 66 |

In **Second Nature** seas, [four additional inputs](../LumenCore/Core/social.h) describe experience with the nearest visible neighbour. The actor gets 16 more weights and the critic gets four. This brings the total to 716. The extra inputs participate in the same prediction error, normalisation, imitation and trace updates. They bypass the recurrent layer. A Lume uses only experience recorded before the current sighting. Its own name, the other animal’s identity and their relationship in the family tree stay outside the network.

A founder starts with all 20 extra weights at zero. Each starting social motor weight in a child is `0.97 × (parent’s starting weight + 0.68 × parent’s lifetime change)`. The new columns use no mutation draws. The critic, eligibility traces and personal records begin empty. [The controlled tests](Recognition.md) distinguish the ability to learn from an encounter from the possibility of a stable bond.

1. **Estimate before updating.** Each cell moves partway from its previous state towards its new activation. The mixing rate ranges from 0.18 to 0.675. The critic estimates the value of arriving in this state. The prediction error is `clamp(reward / 11 + 0.96 × value − previous forecast, −1.5, 1.5)`.
2. **Credit earlier decisions.** The prediction error acts on the stored traces. The usual actor, recurrent and hand traces retain 0.84 of their previous value per decision. The critic retains 0.67. In `learn_hidden()` the norm of the error-driven step is capped at 0.09 before a small pull towards the birth weights and clipping.
3. **Recompute from the same past.** After the hidden update, the controller recomputes memory from the same incoming state. It also evaluates the birth network on that state for the inspector. The difference measures the effect of using different weights at this instant. To see later consequences, run the simulation forward on copies.
4. **Sample and record.** A juvenile may apply imitation. The actor adds 0.285 times the sum of three independent uniform draws on [−1, 1] per output. The policy update uses the score of this distribution with capped tails. The hand uses a scale of 0.35. The controller records new traces for future credit.
5. **Pass credit through time.** `assign_hidden()` combines the policy signal with a smaller critic contribution. It uses cached inputs and activation slopes for up to four recurrent transitions, with the current recurrent matrix in the reverse pass. This approximation treats previous movements fed back through sensors as observations. The decaying traces can carry credit further.

These two kinds of memory serve different purposes. Recurrent activity influences what a Lume does now. An eligibility trace affects which weights change when the consequences arrive. [Inheritance](../LumenCore/Core/brain.h) passes on part of the change in policy weights while resetting both forms of memory and the critic. This is an explicit simulation rule. It lets us test how parental learning interacts with mutation and selection.

## Counting experiments

| Test | How to count it | What varies |
| --- | --- | --- |
| [Isolated controller](../Tests/Probe.c) | **8,192 episodes** across 64 seeds × 2 cue mappings × 8 controller settings × 8 task and delay combinations | Four memory gaps, three reward delays and one rule reversal task |
| [Food patch switch](../Tests/Switch.c) | **576 continuations** across 32 seeds × 2 orientations × 9 settings | The more productive patch moves to the other side |
| [Shelter study](Study5.md) | **343 runs** across 48 study seeds plus one demonstration, each under 7 conditions | Grip, learning, imitation, inheritance and shade |
| [Long Watch](LongWatch.md) | **108 field runs**, 48 pairs × 3 hours and 6 pairs × 24 hours, totalling **576 world-hours** | Allow or freeze lifetime weight changes throughout a sea |
| [Moving target](../Tests/Hunt.c) | **220,944 paired trials** from the ordinary seas, 110,352 in the survey and 110,592 in the day-long runs | Give an adult fresh memory and compare current with birth weights on the same course |
| [Natural scenes](../Tests/HuntFork.c) | **50,342 paired continuations** from the 48 ordinary survey seas | Keep each adult’s memory and neighbours, replace its recurrent, motor and hand weights on one copy, freeze learning on both for six seconds |
| [Social discrimination](Recognition.md) | **256 fresh controllers** plus 64 development seeds. The 5,996 natural re-encounters came from 24 of the development seas. | Two equally familiar histories, mirrored poses, two reward assignments and two switches |
| [Social ecology](Data/9.0/Field/README.md) | **1,024 new paired seas** for 30 minutes per arm, following 48 development pairs | Ordinary wild rules and four additional inputs. Both start with the same animals and terrain. |

A trial, a replay and a new world answer different questions. Several trials can start from the same sea or sample the same individual. We count simulated time once for the field study and report the short trials separately. For the field intervals the analysis resamples **whole paired seeds** 10,000 times. Sampling ticks independently would mistake a long history for many independent experiments.

### Checking the numbers

- **Controller episodes.** [Probe.csv](Data/6.0/Probe.csv) has four checkpoints per episode. Count only the last (`through` equal to 192 or 256) and sum that column for 2,031,616 scheduled decisions. This excludes extra one-step memory wipes. The [chart](Images/credit.svg) shows the decay of one trace contribution in isolation on the left. On the right, use `task=credit`, `through=256` and the `active` and `long` settings. Counts at that checkpoint cover decisions 129–256. A gap of eight means eight unrelated decisions intervene before the reward arrives.
- **A changed rule.** In [Lab.h](../Tests/Lab.h) the longer trace changes actor and recurrent retention from 0.84 to 0.94. The hand and critic keep their usual rates. Average the two [patch orientations](Data/6.0/Switch.csv) within a seed. In the [ordinary pilot](Data/6.0/Pilot.csv) use tick 9,600 for ten minutes. The denominator there is time alive across the population. The switch follows only the starting cohort, including deaths in its denominator.
- **Adult comparisons.** Sum `trials` for `frozen=0` in [Survey](Data/7.1/Survey/Probes.csv) and [Day](Data/7.1/Day/Probes.csv). For natural scenes sum `samples`, `any`, `birthAny`, `won` and `lost` in [Forks.csv](Data/7.1/Survey/Forks.csv). Both versions succeeded in 594 − 397 = 591 − 394 = 197 scenes. These pooled counts differ from the [mean rates across seeds](Data/7.1/Survey/Intervals.csv), where each sea has equal weight.

## Can we show learning on a controlled task?

Yes. In the [delayed reward test](../Tests/Probe.c) a single input carries a signed cue. In one version a positive turn earns a reward for a positive cue. In the other version the same turn earns a penalty. The animal never sees which mapping is in force. After each scored turn the test supplies unrelated cues before delivering the outcome.

At a delay of two intervening decisions, the usual learner got **68.82%** of the scored turns right over decisions 129–256. The frozen controller scored **50.00%** across the two mappings. The gain was **18.82 percentage points** with a paired 95% interval of **16.09 to 21.56** across 64 seeds. To check it, find `credit-2` in [Intervals.csv](Data/6.0/Intervals.csv). That file subtracts active from frozen, so the signs are reversed.

This tests the game’s own `respond()` function with artificial inputs and rewards. A free-swimming Lume must find food, survive contact and reproduce. Success on the isolated task gives us a reason to try a field experiment.

## Which changes earned a place in the game?

The [trial protocol](TrialProtocol.md) set a 10% target on the food switch and required a positive field result. Here are the paired differences for the longer trace against the usual learner on the same 32 pilot seeds.

| Measurement | Mean difference | Paired 95% bootstrap interval |
| --- | ---: | ---: |
| Switch, food energy per starting animal in 48 seconds | +4.58 | +0.68 to +8.97 |
| Ordinary sea, food energy per 100 Lume-seconds at ten minutes | −4.63 | −8.75 to −0.55 |
| Births per sea at ten minutes | −16.91 | −27.09 to −6.97 |

The switch gain was 8.55%. The new setting stayed in the lab. There is also uncertainty about how much the existing learner helps. In the separate 64-seed baseline, active learning gained 1.09 food energy per 100 Lume-seconds compared with frozen weights. The interval ranged from −1.45 to +3.75. A striking replay can coexist with a small or uncertain population effect.

[Paired analysis](../Tests/Paired.cjs) · [Intervals and sign counts](Data/6.0/Intervals.csv) · [Other controller and social experiments](Intelligence6.md#evidence-and-release-decision)

## Revising a social memory

In [Familiar Faces](Adaptation.md), giving a Lume a second, shorter record improved accuracy over the first 32 choices after a switch by 1.94 percentage points. The interval from 1.42 to 2.50 points fell below the three-point threshold. The shipped learner keeps its existing traces. The [encounter history](FamiliarFaces.md) reconstructs observed events separately from the animal’s own memory.

The [shelter replay](ShelterTiming.md) traces all 1,024 earlier world pairs. The largest differences arose as guests benefited from more than one mover’s work in the same structure. The original uncertainty remains, so ordinary wild seas stay the default.

## The First Neighbours

The [continuity study](Continuity9.md) follows a fixed location through changes of material and visitors. A child could use a structure after an empty interval, and a former guest could move a frond. No site passed the full settlement test. The timeline shows the recorded events without assigning roles to Lumes or changing their incentives.

## A Light Between Us

The [light and teaching experiments](Transmission.md) isolated one sender at a time. Masking its pulse reversed 176 of 5,719 ordinary turns and 199 of 5,705 Second Nature turns. The six-second food comparison showed no reliable advantage in either ecology. A separate experiment found no reliable transmission of a useful route across two lessons. The learner stays unchanged.

## The Cost of Thought

The [sibling and inheritance study](Cognition.md) compared eight ways of passing on motor, recurrent and hand weights at the same birth. More food in a short trial did not establish greater reproductive success. Two promising results changed direction on repeat. Both live ecologies keep their original inheritance rules and ten memory cells.

## A Moment Ahead

The [forecast experiment](Forecasts.md) records an estimate before the next movement, then reveals what happened six or 24 ticks later. Follow Bela through two decisions in the [research replay](../Tests/Forecasts/View.cjs). The predictor lost to a simple directional cue in the steering comparison, so it stays in the experiment.

## Earlier simulation studies

The [historical studies](EarlierStudies.md) cover pursuit costs, inheritance, partner recognition, imitation, shelter use and feeding. Their reproduction guide uses the original simulation and identifies experiments that shared the same seas.

## Reproduce a result

With Node.js, run `node Scripts/ResearchFigures.cjs` from the repository root. It checks the archived episode counts and both generated SVGs. Use `--write` to regenerate them from the archive. The [figure script](../Scripts/ResearchFigures.cjs) has no package dependencies.

For the native simulation, use the [Windows build tools](Build.md#build-on-windows) and PowerShell 7. This comparison checks the newly simulated paths against the archive, including both endpoints and every tick in between.

```powershell
./Scripts/Intelligence.ps1 -Test Replay
if ($LASTEXITCODE) { throw 'Replay failed' }
Compare-Object (Get-Content Notes/Data/6.0/Paths.csv) (Get-Content Saved/Trials/Replay/Paths.csv) -SyncWindow 0
```

A matching table produces no differences. Run `./Scripts/Intelligence.ps1 -Test Probe` for the controller trials. The [intelligence report](Intelligence6.md#reproduce) lists the field and switch commands. [The Long Watch](LongWatch.md#repeat-the-experiment) includes a one-sea example and the full pursuit study.
