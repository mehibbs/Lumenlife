# Social memory in ordinary seas

Does the extra record of familiar neighbours change how a whole sea develops? The native survey runs each seed with the historical wild rules (`social=0`) and four additional memory inputs (`social=1`). Both worlds start with identical bodies and geography. Each then runs freely. The new inputs describe earlier sightings, gifts received, energy lost to the neighbour and meals shared with it. They enter the critic and motor readout. There is no reward for meeting someone again.

## Reproduce

Use PowerShell 7, Node.js 24, the Visual Studio C++ tools and a Windows SDK from the project root. The recorded runs used MSVC 14.44 and strict floating point.

```powershell
./Tests/Social/Run.ps1 -Smoke
./Tests/Social/Run.ps1 -Workers 2
./Tests/Social/Run.ps1 -Timing
```

The [runner](../../../../Tests/Social/Run.ps1) builds [the survey](../../../../Tests/Social/Survey.c) with the existing `active` lab counters and separately builds the production integrator without those counters. On the first and last seeds it compares all four checkpoints in both arms against production, including the world, ecology and social hashes. The first two development seeds are the smoke check. The complete study uses 71001–71048 and writes to `Saved/Social/Field`. Add `-ReportOnly` to repeat the [analysis](../../../../Tests/Social/Report.cjs). After interruption, `-Resume` uses the existing executable and its matching per-arm records in the same output folder.

[Field.csv](Field.csv) contains 48 matched pairs of half-hour runs. All 48 historical controls reproduce the [7.1 observations](../../7.1/Survey/Field.csv) at 30 minutes, including both original hashes. The two 24-seed blocks in [Effects.csv](Effects.csv) are also reported together. Their 30-minute food-rate differences point in opposite directions. The combined change was +0.36 per 100 Lume-seconds, with a paired 95% interval of −2.10 to +2.68. These are development seeds.

## Read the measurements

Each row describes the sea through minute 2, 10, 12 or 30. Checkpoints within one sea share the same history. Empty periods, deaths and later founding populations remain in the record. A generation value is the highest reached so far.

| Field | Definition |
| --- | --- |
| `bodyTicks`, `foodRate` | Sum the population at the start of each tick and divide by 16 for Lume-seconds. Food counts absorbed lights, both shares of pearls and remains. Food, gift counts and drain counts have separate rates per 100 Lume-seconds. |
| `eligible60`, `survived60` | Count all buds with at least 60 seconds of follow-up and the subset alive at exactly that age. The summary omits the percentage at a horizon if any sea lacks an eligible birth. |
| `lines`, `effective` | Count original founder lines still alive and compute the reciprocal of the sum of squared population shares of those lines. Both measures stay at zero after the first extinction. |
| `firstEmpty`, `emptyTicks` | First tick ending with nobody alive, or zero if none, and total time empty in ticks. Extinction incidence includes seas that later repopulated. |
| `firstSite`, `shared` | First tick meeting the game's shared shelter milestone, or zero if absent, and total shade credits for users other than the mover. A user can earn more than one credit. Pearl meals are counted separately. |
| `turnTicks`, `longestQuietTicks` | Count living body ticks from the 96th consecutive tick of a same-sign turn above 0.7 in absolute value. Quiet time is the longest stretch with no new encounter of any kind in the event ring. |
| `overlapTicks` | Ticks with three or more adults on each side of the [main feeding screen](../../../../Tests/Hunt.cjs). Use completed eligible lives, exclude the first 60 seconds of each life, and divide by all elapsed time. |
| `decisions`, `observed`, `visible` | All decisions, those with the animal still alive at the end of that tick, and the observed subset with a positive neighbour proximity input. |
| `remembered`, `drive` | Observed decisions with a nonzero memory input and those with a nonzero contribution from those inputs to any raw motor score. The four individual cue counts can overlap. Neither count establishes that the final action changed or that a choice helped. |

## Compare paired outcomes

The unit is one seed. Differences are social minus ordinary, with percentage measures expressed in points. For continuous measures the interval uses the 250th and 9,750th sorted estimates from 10,000 paired bootstrap draws with replacement. For site incidence and extinction, the two discordant proportions have exact binomial bounds at 0.0125 per tail. Subtract opposing ends to give conservative 95% bounds on their difference, even at zero discordance. Intervals are per measure.

[Margins.csv](Margins.csv) compares each measure to its preservation threshold. A positive lower bound clears the check. For food, exposure, births, effective original founder lines and shared shade credits, resample the paired difference between the social value and 90% of its control. At minutes 10 and 30, the limits on added extinction and sustained turns are 5 and 0.10 percentage points respectively. At minute 12 the limit on lost site incidence is 5 points. A wide interval can leave a check unresolved even when its point estimate is favourable.

## Native timing

Run the timing command separately on a quiet machine. [Timing.csv](Timing.csv) records eight alternating pairs after a warm-up pair, with one timing per native tick including the ordinary history observer. Each pass repeats ticks 9,601–11,520. Compare like populations. Sea 70037 stays busy under both settings, while 70057 ranges from 5–8 under the historical rules and 48–58 with social memory. Three extra seeds were chosen after checking population counts. Sea 71003 has similar occupancy in both arms. The historical run of 71008 and the social run of 71046 provide low-population samples from different seeds. These timings include the cost of any population change and exclude rendering.
