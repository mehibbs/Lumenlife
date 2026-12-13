# A meal ahead

[Historical study · Use the original simulation to repeat these tests](EarlierStudies.md#reproduce-the-historical-runs)

How far can a short forecast take a Lume? We tested one decision at a time, froze the model and tried it across entire seas. We also tested how much of a parent's learning reaches a child and whether facing a neighbour changes the return on a chase. All changes live in [native experiments](../Tests/Horizons/). The game does not use any of these steering aids or feeding changes.

## The steering test

Use the historical wild 71001–71024 seas for 30 minutes at 16 Hz. At six-second boundaries from minute one, select at most one animal aged at least 30 biological seconds scheduled to decide on the next tick. Break ties by a hash of sea, tick and ID without drawing from the simulator. Of 6,960 time slots, 6,549 had a candidate. Keep all eligible subjects regardless of their later survival or encounters.

From the same preceding state run the original choice and two alternatives that add −0.42 or +0.42 to the sampled turn after the hand adjustment. Clamp to [−1,1]. Intervene once. The normal six-tick decision cycle resumes. The input features agreed at the selected decision, and all 6,549 ordinary six-second copies matched the continuing trajectory byte for byte. Later random draws can diverge on the altered paths. Food includes solo lights, pearls and scavenging, excluding gifts and drains. Count food and births before death, with zero remaining energy after death.

On 3,276 samples from 71001–71012 fit one model per turn adjustment to predict its effect on food 24 ticks later. Solve ridge regression with a penalty of 10 on every raw coefficient including the intercept. The [19 local features](../Tests/Horizons/Trial.h) are selected existing sensory measurements, turn, pace and their products. Choose the predicted best of the original (advantage zero) and the alternatives. An additional external memory test adds presence, forward and lateral bearing to the last eating position, capped distance, capped age and a bearing product. The mirror flips the lateral component and its product. These are perfect relative measurements of an old location. There is no map of future food. The simple comparison steers by the sign of the lateral solitary-food or remains cue if detected, otherwise the paired-food cue. No cue means no change.

| Choice over 3,273 different scenes in 71013–71024 | Mean food at 1.5 s | Mean food at 6 s |
| --- | ---: | ---: |
| Ordinary | 1.444 | 4.941 |
| Simple direction | 1.533 | 5.034 |
| Local forecast | 1.568 | 5.098 |
| Forecast with remembered meal | 1.566 | 5.054 |

Compared with ordinary play, the local forecast added 0.125 food [0.063, 0.182] at 1.5 seconds. It improved 65 outcomes, worsened 35 and tied on 3,173. It requested a change on 2,740 occasions. Its advantage over the simple direction was 0.035 [−0.014, 0.085]. The extra memory gained −0.002 [−0.020, 0.017] against local cues. The subgroup ≥72 units and ≥6 seconds from its last meal also showed little benefit. This limited memory test concerns one spent food location. It does not test a learned route to a durable shelter.

## Whole seas

The local estimate cleared the preselected positive lower bound against ordinary play. Apply its frozen coefficients at every decision from age 30 seconds in a different 24 seas, 71025–71048. The controller continues to learn in all three conditions. The frozen evaluator receives local inputs and the sampled action only. It never asks the running simulation for a future state. Both interventions supply substantial outside guidance, changing the requested turn on roughly four decisions in five.

| After 30 minutes, means over 24 seas | Ordinary | Forecast | Simple direction |
| --- | ---: | ---: | ---: |
| Food per 100 Lume-seconds | 84.28 | 86.50 | 88.35 |
| Births | 337.50 | 428.25 | 441.42 |
| Joint pearls opened | 123.08 | 179.92 | 291.58 |
| Sustained turning, percent | 0.126 | 0.243 | 0.056 |
| Highest generation | 20.17 | 18.83 | 17.75 |
| Seas reaching extinction | 2 | 0 | 0 |

The forecast gained 2.21 food per 100 Lume-seconds [0.23, 4.25] against ordinary and lost 1.86 [−3.27, −0.40] against the simple cue. Its sustained-turn time increased by 0.117 percentage points [−0.005, 0.291] against ordinary. More food and more births can coincide with slower generational turnover. These interventions change whole trajectories. They do not establish foresight in the existing controller.

## Across generations

In the first 24 seas we also multiplied the learned contribution to each bud's initial recurrent, motor and hand weights by zero or by a varying multiplier. The multiplier starts at 1 in founders. Each child adds uniform noise in [−0.08, +0.08] to its parent's multiplier on a separate deterministic stream and clips to [0.6, 1.4]. The child's value applies to that birth. Keep the original mutations, base weights and scaling. The usual and omission arms track the same marker without using it in decisions or inheritance of neural weights.

At 30 minutes the ordinary, zero and variable groups averaged 87.15, 81.34 and 84.45 food per 100 Lume-seconds. Omission reduced mean births by 45.54 [−75.88, −17.29]. The variable multiplier changed mean food rate by −2.70 [−5.31, −0.22] and births by −15.13 [−41.46, +13.67]. Its mean value in living animals differed from the neutral marker by +0.014 [−0.057, +0.083]. These half hours cannot distinguish selection from drift. This repeated change across all births differs from omitting one direct contribution at a [single birth](Balance.md).

## Does the angle of a catch matter?

On 71001–71048, independently compare ordinary rules with two alternative worlds. At the end of movement, before any contact push, record positions and headings for every body. Multiply each eligible uncapped draw by 1 + 0.20 × the cosine of that actor's heading to the other. Use 1 for coincident points. Calibrate a uniform comparison for each seed by dividing total potential directional draw by total ordinary draw on that seed's original offers. This retrospective control matches offered draw on the original opportunities only. Conversion, guarding, gifts and the membrane remain intact. Full and fatal contacts can still depend on update order. Mirror, reversed order on a nonsaturating pair, coincidence and newborn checks run before the field comparisons.

Immediate balance is absorption less the reverse transfer removed from the pursuer at the same tick. Across the first and second 24-sea groups the directional change improved mean balance per paid pursuit by +0.88 [0.21, 1.53] and +0.86 [0.24, 1.51] against ordinary. Against uniform, differences were +0.67 [−0.08, 1.41] and +0.57 [−0.22, 1.30]. The fraction of costly catches fell by 6.96 and 6.04 percentage points against uniform.

The [primary feeding screen](LongWatch.md) found zero time with three adults of each pattern together in all 144 half-hour trajectories. Changes in the broader measure were inconclusive. The short survey cannot settle a long-term evolutionary question. A better average contact did not establish specialisation.

## Repeat and audit

PowerShell 7, Node 24, Windows SDK 10.0.26100.0 and MSVC 14.44.35207 with C11 and strict floating point. Steering and inheritance ran on v8.0. Feeding ran on v8.1. Both have identical core rules. The first steering sea also reproduced on 8.1. The ordinary runs matched both historical hashes on all 48 seeds in each experiment. These runs use overlapping development seeds. Avoid counting repeated controls as new worlds.

```powershell
./Tests/Horizons/Run.ps1 -Phase Train
./Tests/Horizons/Run.ps1 -Phase Transfer
./Tests/Horizons/Run.ps1 -Phase Bearing
./Tests/Horizons/Run.ps1 -Phase Report
```

The default location is Saved/Horizons. Transfer checks the training criterion and model before running. Report reanalyses the steering and inheritance files. Use `node Tests/Horizons/Bearing.cjs . Saved/Horizons` to reanalyse the angular comparison. For a short check add `-Smoke` to Train or Bearing. The generated source copies and raw trajectories stay in Saved.

[Sample counts](Data/Horizons/Cohort.csv) · [Coefficients](Data/Horizons/Model.csv) · [Decision means](Data/Horizons/Forecasts.csv) · [Selected examples](Data/Horizons/Examples.csv) · [Worlds](Data/Horizons/Worlds.csv) · [Effects](Data/Horizons/Effects.csv) · [Angles](Data/Horizons/Angles.csv) · [Diet](Data/Horizons/Diet.csv) · [Angle effects](Data/Horizons/AngleEffects.csv)

World arms are 0 ordinary, 1 omit direct learned changes, 2 variable transfer, 3 forecast, 4 simple direction. Angle arms are 0 ordinary, 1 directional and 2 uniform. Food rates divide by summed pre-step exposure. Empty time includes reseeding. Effective founding lines use the inverse concentration of surviving original roots and score zero on complete loss. Sustained turning counts ticks at and after 96 consecutive ticks of same-sign controls exceeding 0.7 in magnitude. The steering experiment samples after the step and the angle experiment before contact. Marker spread is the root mean square deviation from 1. Angles use the same completed-life filters, era boundaries and eligibility rules as the earlier balance study.

The fitting objective weights individual scenes equally. Evaluation and world contrasts give each seed equal weight. Intervals resample whole paired seeds 10,000 times using [the earlier procedure](../Tests/Balance/Stats.cjs). They are exploratory, without adjustment for multiple comparisons. Sparse outcomes and all-zero screens need separate confirmation.
