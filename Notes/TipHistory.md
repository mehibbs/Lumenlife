# When one side of a split hand reaches farther

In Sea 71018, #215 missed reed 33 twice. On a copy with two separated
tips, the same side reached it both times. At tick 18,816 one of the
nine single-tip growth settings could also take a reed. One tick later
every single setting missed. **Only one tip touched the reed** in either
projected pickup.

That distinction held across all 24 attempts where a projected pair
could grab something and all nine singles missed. They came from eight
animals in four previously studied seas. Eighteen of them were in
71006 alone. These are examples of a different reach envelope at fixed
body position, pressure and inherited reach. They give no evidence that
bearing on a shaft in two places was necessary to make those pickups.

## How often the opportunity arose

We replayed 48 historical Endless Forms seas under rule 110. Each ran
for 28,800 ticks. The animals really lived, budded and died in these
histories. A separate reader projected splits, losses and changes of
spread onto those births. Every comparison leaves the original sea
unchanged. There is no feedback into movement, energy, survival or the
number of offspring.

The replay recovered 17,810 lives, 7,700,134 free attempts, 152,605
grabs and 7,040,986 held ticks. Of those grabs, 54 ended on the pickup
tick. Across 16,220 buds the projection proposed 495 changes to tip
count. It accepted 214 splits and 33 losses. It rejected 25 splits of an
already divided hand and 223 losses of the last tip. Of the splits,
186 initially put both centres at the same place.

A separated pair appeared in 1,054 buds in 37 seas. Of these, 569 kept
the same separated pair and spread through two consecutive links in
28 seas. The control that copied a terminal without changing its spread
on the splitting birth gave 875 separated buds in 32 seas. The comparison
below uses the mutable projection. Only 36 seas had a free attempt by
a carrier with separated tips.

| Observed inputs with a projected spread | 71001–71024 | 71025–71048 | All |
| --- | ---: | ---: | ---: |
| Seas with attempts | 18/24 | 18/24 | 36/48 |
| Free attempts | 237,738 | 149,299 | 387,037 |
| Actual grabs | 5,559 | 4,400 | 9,959 |
| Projected grabs | 2,898 | 2,792 | 5,690 |
| Both tips touched the winning shaft | 1,913 | 2,209 | 4,122 |
| Only projected could grab | 39 | 9 | 48 |
| Only actual could grab | 2,700 | 1,617 | 4,317 |
| Both grabbed different shafts | 32 | 38 | 70 |
| Projected grabbed while all nine singles missed | 22 | 2 | 24 |

Weighting each informative sea equally, actual pickups occurred on
2.236% of attempts and projected pickups on 1.290%. Six seas had gains,
34 had losses and six had both. The 4,122 double contacts occurred in
35 seas. A double contact is a geometric opportunity. It cannot establish
a successful carry, a better meal or a reproductive advantage.

Imposing the widest spread on **every** attempt gave 205,841 pickups,
including 26,304 double contacts. Imposing the narrowest nonzero spread
gave 85,851 pickups, including 63,296 double contacts. Those deliberately
altered comparisons show how a wider grasp can make it harder to bring
both tips to the same shaft. They describe a different set of inputs
from the projected carriers above.

## One family, two pickup attempts

[Sea 71013](Data/11.1/History/Births.csv) entered a second era.
Founder #79 joined at 7,864. At tick 12,465, #154 budded from #146.
The projected instruction copied terminal 79 to 154. The centres coincided
along this branch through #282. At 21,506, #292 took a step of −1 on
the spread scale, moving each centre an eighth of a body radius away
from the middle. At 22,497, #308 lost key 79 and retained the copy, 154.
The surviving key still points to its original source.

| Tick | Observed #292 | Same pose with the projected pair |
| --- | --- | --- |
| 22,172 | Picked up reed 119, revision 4 | Both missed |
| 22,200 | Picked up reed 73, revision 29 | Key 154 reached it alone |

Both shafts dated from tick 3,937 in the earlier era. All nine single
growth settings could reach a reed on **each** attempt. Each row in the
[encounter table](Data/11.1/History/Encounters.csv) uses a fresh copy
of the observed turn. The second input still comes from
the actual life, with all the effects of the first pickup intact.

## What was checked

The [protocol](../Tests/TipOracle/Protocol.md) fixes which opportunities
count and how to handle ties, loads and releases. The reader adds
observation points to a disposable translation unit. This retains the
actor's pose even if it dies before the end of that tick. The native
input, stepping order and ordinary random stream stay unchanged.

* The [audit](Data/11.1/History/Audit.csv) compares cumulative native
  hashes, draws, lives, attempts, costs, held ticks and releases with the
  published rule 110 stops. A grab can end on its pickup tick. Only a
  grip still held at tick end enters `retained`.
* At each post-turn attempt, an independent calculation checks the
  closest eligible tip, a second point on that same shaft and a hypothetical
  immediate pull. It tests active contact, the same net force applied at
  the primary, the primary's share alone and full stiffness there. It
  checks single and coincident controls again at the real haul. The
  [constructed cases](../Tests/TipOracle/Fixtures.h) include signed zero,
  exact tangency, simultaneous claims, separation, strain release and
  saturated torque. A changed moment alone says nothing about holding
  the shaft through a longer turn.
* The [development table](Data/11.1/History/Development.csv) counts
  buds by sea and cutoff. `paired` and `separated` include all such buds,
  including those that died by that cutoff. `twoLinks` requires the same
  pair and spread across two consecutive transmissions, even at zero.
  `twoSeparated` also requires nonzero spread. The duplication control
  suppresses the dimension step only on the splitting birth.
  [First edits](Data/11.1/History/FirstEdits.csv) and
  [first contacts](Data/11.1/History/FirstContacts.csv) use the earliest
  tick then lowest serial per sea and category. One event can be first
  in more than one category.
* The [projection](Data/11.1/History/Projection.csv) counts attempts
  with separated tips. `coincident` is a separate count. The
  [spread sweep](Data/11.1/History/Spread.csv) imposes each positive
  half-spread on **every** native free attempt. `only` requires no pickup
  at all across the nine single growth instructions. `uniqueShaft`
  requires that none could touch the winning reed, including when a
  different reed would have won. Reach, pressure, growth stage and
  earlier claimants stay fixed. The [block rates](Data/11.1/History/Blocks.csv)
  give each sea with attempts equal weight. Empty rates mean there was
  no denominator.

## Reproduce

The full run used the [reader](../Tests/TipOracle/History.c) at
`4ebe354cc00f3d50bb6a33d3b2d7b51265b1ad2b` with the pilot executable
recorded in the protocol. The offline reader reconstructs all birth
instructions and verifies [LF-normalised hashes](Data/11.1/History/Digests.csv).
Run the first command for the short native tests and stored tables.
The second checks the stored tables alone.

```powershell
./Tests/TipOracle/Run.ps1
node Tests/TipOracle/Check.cjs Archive
```

To regenerate the full tables, use fresh pilot and survey tags. The
survey uses the tested pilot executable. The final command rebuilds
the tables under `Saved/TipOracle/History/Generated` from those raw files.

```powershell
./Tests/TipOracle/Run.ps1 -Phase Pilot -Tag ThreeSeas
./Tests/TipOracle/Run.ps1 -Phase Survey -PilotTag ThreeSeas -Tag History
./Tests/TipOracle/Run.ps1 -Phase Check -Tag History
```
