# What a Lume learns in 3.0

Each Lume has its own small recurrent neural network. Every six simulation ticks (0.375 simulated seconds) the animal senses its surroundings, updates the network from the preceding experience and samples four continuous controls. A longer run can favour inherited changes through differential reproduction. No target action, partner, route or landing time is supplied during play.

## The learning rule

The network contains **630 trainable scalar weights**. Its ten hidden cells have 320 sensory and 100 recurrent connections. Four action outputs use 168 weights, and a value estimate uses another 42. The 32 input slots include a constant bias. They cover energy, relative positions, nearby activities, social history, light, terrain, boundaries, earlier movement and environmental traces. The physics still determines what a turn, transfer, signal or meal does. Inventing additional controls would require new sensors or motors.

1. The ten cells integrate their preceding state with a saturating weighted sum of sensory values and all ten preceding states. The new-state fraction ranges from 0.18 to 0.675. Each output and the critic see the sensors and updated memory directly.
2. The reward is the preceding interval's net energy return from food, contacts and costs, excluding the energy spent to produce offspring. The critic predicts discounted return in units of 11 energy. Temporal-difference error is clipped to ±1.5, with discount 0.96. The world score, camera and observer tools never feed a bonus into the learner.
3. Both action and hidden weights use eligibility traces with a decay of 0.84. The critic's own trace decays by 0.67. A trace keeps a fading record of recent sensitivities. An outcome can therefore change the tendency to repeat decisions taken before the latest one.
4. The actor samples a bounded motor command by adding exploration before a smooth saturation. The update uses a clipped location score for the sum of three uniform draws. Its constant scale is part of the learning rate. A shared hidden layer receives that policy signal plus a smaller critic semi-gradient. The gradients propagate through up to four recurrent transitions, including each cell's direct carry path. The reverse pass uses cached states and slopes with today's recurrent matrix, an approximation when weights have changed across those transitions. Sensory observations are treated as external inputs.
5. A genetic trait adjusts step size. Feature normalization, clipping, weak attraction toward starting weights and a cap of 0.09 on the norm of the hidden trace step limit sudden changes. Young observers can additionally imitate the observed motor outputs of a nearby successful adult. That separate imitation step affects the action weights.
6. At reproduction the hidden weights incorporate 52% of the parent's lifetime change before a 0.986 multiplier, mutation and bounds. The action weights incorporate 68% before a 0.97 multiplier, mutation and bounds. A child starts with empty memory, critic, experience and eligibility. These fractions are game design choices.

The display compares two noiseless responses to **the same** incoming sensations and previous memory. The first response uses birth weights for both layers, the second uses current weights. This single-decision comparison cannot recover the life the animal would have led without learning. The actual motor includes exploration. The hidden activation history, birth weights, learned weights, critic and eligibility all travel with a saved world.

## Why use a short history?

The 2.1 network trained the actor and value readouts. Its hidden matrix was inherited and fixed during life. In 3.0 those connections can adapt too. [Irie et al., ICLR 2024](https://proceedings.iclr.cc/paper_files/paper/2024/hash/74aec30590e07dbe2e29879f9df14fb2-Abstract-Conference.html) and [Farr et al., 2026 preprint](https://arxiv.org/abs/2605.24709) explore more extensive online recurrent gradient calculations and architectures that make them tractable. This game keeps dense cross-cell recurrence and a four-step rolling history to control the cost of hundreds of independent learners and exact replay snapshots.

Work on stable updates in [Elsayed et al.](https://arxiv.org/abs/2410.14606) and [Sharifnassab et al., ICML 2026](https://proceedings.mlr.press/v306/sharifnassab26a.html) informed the focus on limiting individual updates. The game uses its own simple bounds. It makes no guarantee about convergence or the size of a resulting behavioural change.

## Reproducing the checks

Run from the root of the extracted source package in PowerShell with Node 18 or later. The first two tests use the shipped WASM directly. The two experiments also need a compiler. Zig 0.14.1 was used for the reference build.

```powershell
node neural/live-test.cjs
node neural/benchmark.cjs
& ./neural/build-probe.ps1 -Compiler zig
node neural/conditioning.cjs
node neural/field.cjs zig
```

### Live simulation

The live test creates two copies with identical initial sensation, state and randomness. Giving one copy an additional five energy units of reward alone changes both sensory and recurrent weights. Another matched intervention changes a parent's learned recurrent connection immediately before reproduction. The child's corresponding weight shifts by 0.51272 times the intervention, matching the two inheritance factors.

An independent JavaScript forward pass reconstructed the stored preferences and memory in 3,420 observations from eight worlds. Resetting only the hidden weights in this calculation moved 3,418 responses by more than 0.00001 mean absolute motor preference. The mean shift per motor was modest at 0.0040 on a scale from −1 to +1. The test also checks exact recovery across different simulation step groupings and rejection of a non-finite hidden weight.

### Controlled conditioning

The disposable probe builds the same C learning step with an isolated sensory input. It never ships in the game executable. A finite-difference check through four frozen-weight transitions found a maximum absolute derivative error below 0.00000006 across all 420 hidden connections.

For each of 64 initial seeds we ran two opposite reward rules using matching cue and exploration draws. A random binary cue reached one input. Scalar feedback was proportional to the signed turn in the reinforced direction. Neither the direction rule nor a target movement was given to the network. No parent, teacher or population selection took part.

- **Delayed feedback** used 480 decisions. Two more decisions intervened before the outcome reached the learner.
- **Missing cue** used 240 pairs of decisions. The cue disappeared before the second decision, the only action scored. Feedback arrived at the next decision.

Percentages show how often the **actual sampled turn** had the reinforced sign in the final quarter. Frozen controls still carried recurrent memory. The partial-training controls included a learning critic.

| Trainable components | Delayed feedback | Missing cue |
| --- | ---: | ---: |
| None | 50.00% | 50.00% |
| Hidden and critic | 52.03% | 51.85% |
| Action readout and critic | 82.77% | 55.23% |
| All | 76.65% | 55.77% |

Both controls and full training are informative. The hidden layer alone can modify behaviour under a reward signal. Readout-only learning did better on the visible-cue task. All versions had difficulty retaining a disappearing cue. These tests establish a learning mechanism within individuals. They do not establish superior survival in every world, general intelligence or intentional communication.

### Does learning help the population?

Across 64 paired worlds, lifetime training produced **no clear increase in food collection or births**. In this test the number alive at ten minutes was lower with training. The ability to learn from feedback and the ecological value of those changes are separate questions.

The `field.cjs` experiment builds a temporary instrumented copy of the C sources inside a new `neural/field-build-*` directory. It checks every result against [the reference CSV](field-results.csv). The test uses seeds 1001–1064 with 30 founders each, no nudges and the normal ecology including landfall and automatic reseeding. Starting states match byte for byte. Three pairs also verify that the active variant exactly matches the shipped engine at both checkpoints.

The frozen condition skips all lifetime weight writes, including imitation. It retains the same inherited network structure, recurrence, activation updates, motor exploration, mutation, signals and reproduction. It still consumes the random draws for observing a teacher. The streams start identically but naturally diverge as different actions change encounters and births. The experiment compares the whole learning system, including transfer of learned changes, and cannot isolate the contribution of one layer.

| Mean at 600 simulated seconds | Active | Frozen | Paired difference, approximate 95% interval |
| --- | ---: | ---: | ---: |
| Single food pickups per 100 creature-seconds | 6.060 | 5.989 | +0.070 [−0.113, +0.254] |
| Single food pickups per world | 655.75 | 674.64 | −18.89 [−66.93, +29.15] |
| Paired food pickups per world | 13.41 | 14.38 | −0.97 [−3.24, +1.30] |
| Births | 39.98 | 42.44 | −2.45 [−6.31, +1.40] |
| Living population | 11.55 | 15.06 | −3.52 [−6.55, −0.48] |
| Living lineages | 2.19 | 2.53 | −0.34 [−0.73, +0.04] |
| Highest generation reached | 7.17 | 7.11 | +0.06 [−0.42, +0.55] |

Each pair contributes equally. The script counts all regular pickups and the exact number of animal movement ticks, including animals that died. Per-capita pickup rates use these ticks divided by 16 as creature-seconds. The intervals use the mean paired difference ± two standard errors across seeds, before rounding, with no adjustment for comparing multiple metrics. The two-minute checkpoint also showed no clear difference in pickup rates (4.404 versus 4.368) or births (11.16 versus 10.94).

Two active and five frozen worlds experienced at least one extinction. Reseeding adds 30 new founders, which can increase final headcounts. In a descriptive follow-up restricted to the 57 pairs without extinction, mean final populations were 11.32 and 12.60. This subset is selected by outcomes and cannot substitute for the full comparison. A promising next question is how to improve foraging under sparse feedback without prescribing which movements or interactions deserve rewards.

### Engine cost

In a reference Windows x64 Node 24.24.0 run, the 95th percentile time to advance one simulated second was 0.41 ms for 30 founders and 3.86 ms for 256. The matching 2.1 times were 0.22 ms and 2.20 ms. The benchmark uses ten runs of 15 simulated seconds per starting population, alternates engine order and excludes rendering, UI and saving. Host load and processor affect the results. A full uncompressed state grew from 1,248,568 bytes to 2,327,864 bytes.

### Diagnostics for maintainers

The byte offsets exposed by the module are relative to one creature slot. `hidden()` and `bornHidden()` each address a row-major 10×42 float matrix. `policy()` addresses a 4×42 matrix preceded by the same number of birth weights. `memoryState()` contains ten post-decision activations. `experience()` starts with 32 sensations and ten preceding memory values. The latest decision tick is `think() − 6` using the value stored at that offset, after at least one 3.0 decision.

The six floats at `neural()` report the number of decisions since birth or upgrade, last raw reward, absolute hidden update sum, total absolute hidden drift, total absolute action drift and inherited absolute hidden change before mutation and clipping. Magnitudes measure change rather than quality.
