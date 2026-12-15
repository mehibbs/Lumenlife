# What delayed the first shared shelter?

**Keep ordinary wild seas as the default and Second Nature as a separate choice.** In the [9.0 field study](Data/9.0/Field/README.md), 872 ordinary seas and 848 social seas reached the camera milestone by minute 12. The social change was −2.34 percentage points, with a paired 95% interval of −6.99 to +2.32. The lower bound still allows a loss larger than five points. Fourteen of the [15 original checks](Data/9.0/Field/Confirmation/Margins.csv) cleared. This investigation describes the same 1,024 pairs. It leaves that decision intact.

**Most of the gap appeared when guests needed to benefit from two different movers’ work in one structure.** There was no clear shift in the time to first grip, move or shared shade. Later use varied enough that a lasting loss remains possible. These results give no clear reason to change the learner, placement rules or camera threshold.

## A threshold in time

| Minute | Ordinary | Social | Both | Ordinary only | Social only | Neither |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 8 | 360 | 373 | 146 | 214 | 227 | 437 |
| 10 | 675 | 671 | 464 | 211 | 207 | 142 |
| 12 | 872 | 848 | 736 | 136 | 112 | 40 |
| 15 | 966 | 959 | 906 | 60 | 53 | 5 |
| 30 | 1,023 | 1,023 | 1,022 | 1 | 1 | 0 |

In the 136 pairs where only the ordinary sea qualified by minute 12, **135 social seas already had a guest shade credit**. A Lume saved energy thanks to a frond another Lume moved. By minute 15, 83 of those 136 had qualified. In the opposite direction, 110 of 112 late ordinary seas already had a guest credit and 69 qualified by minute 15. Eleven late social and 17 late ordinary seas in those groups had already lost an entire population. All deaths, empty periods, new founding populations and failures remain in the counts.

Counting an absent milestone at 30 minutes, the mean time was 572.79 seconds for ordinary seas and 578.55 for social seas. The paired difference was **+5.75 seconds [−10.53, +22.41]**. A difference at the original cutoff can coexist with little change in the mean.

[Full time course](Data/9.1/ShelterTiming/Curve.csv) · [Late seas including the 40 pairs with neither on time](Data/9.1/ShelterTiming/Late.csv)

## Where the 24-world difference appeared

The [first move](Data/9.1/ShelterTiming/Milestones.csv) averaged 252.5 seconds in ordinary seas and 251.8 in social seas. First shade for a guest averaged 303.5 and 302.4 seconds. The first linked piece with guest credit averaged 336.2 and 339.5 seconds. These means keep every sea, counting a missing event at 720 seconds. In ordinary Sea 91313 nobody had sustained a landing by then. Its first shelter came at tick 20,297.

The groups diverged more when **two different movers’ placements had to benefit guests in the same structure**. Each row below adds a condition to all the rows above it. Every condition must hold together in one group at one tick. A later row can first be met at a different place. The last two columns examine only the late sides of the discordant pairs.

| Reached by minute 12 | Ordinary / 1,024 | Social / 1,024 | Late ordinary / 112 | Late social / 136 |
| --- | ---: | ---: | ---: | ---: |
| Three or more linked pieces, none held | 1,023 | 1,023 | 111 | 135 |
| At least two placed pieces | 1,013 | 1,013 | 101 | 129 |
| At least one piece with linked guest credit | 989 | 980 | 86 | 99 |
| Two pieces with linked guest credit | 924 | 917 | 40 | 50 |
| Two credited movers | 892 | 872 | 17 | 13 |
| Two distinct credited guests | 881 | 857 | 7 | 4 |
| Guest credits at least three seconds apart | 875 | 851 | 2 | 1 |
| Oldest surviving join at least ten seconds old | 875 | 851 | 2 | 1 |
| Generation condition met | 872 | 848 | 0 | 0 |

The [sequence](Data/9.1/ShelterTiming/Stages.csv) locates the difference in this order of checks. Seven extra social seas fell short by the two-credit step, 13 more at distinct movers and four more at distinct guests. Different check orders can assign those differences differently. The largest extra mean wait was 5.67 seconds [−2.08, +13.36] from the first two placed pieces to a group with a credited one. All paired intervals for these waits include zero.

We also looked for [groups missing just one condition](Data/9.1/ShelterTiming/NearMisses.csv) among the 152 ordinary and 176 social seas still waiting. In 19 and 31 seas respectively the only missing condition at some point was a second mover. Group size alone fell short in 24 and 35. No late sea missed only the age condition, and just three per arm lacked only the generation condition. Groups can have different shortfalls at different ticks. In total 46 ordinary and 58 social seas had **any** such near miss.

### Population and opportunity

In both directions the late arm typically had fewer opportunities. By minute 2, population exposure averaged about 4,210 Lume-seconds on each late side, within ten of the other arm. By minute 10 the late side had accumulated less exposure in 115 of 136 ordinary-only pairs and 100 of 112 social-only pairs. By minute 12 late social seas averaged 134 placements and 6.3 stable guest visits against 375 and 44.1 in their ordinary partners. Late ordinary seas averaged 132 placements and 7.0 visits against 415 and 48.6 in their social partners.

In 197 same-seed pairs cumulative exposure differed by at most 10% of the pair mean at **both** minutes 10 and 12. Ten qualified only under ordinary rules and six only under social rules. The capped time difference was +12.51 seconds [−6.58, +31.38]. Both matching on population and selecting discordant pairs condition on what happened after the rules diverged. These comparisons cannot establish why the aggregate difference arose.

## How to read a replay

The [native detector](../LumenCore/Core/materials.h) looks for a connected group of at least three unheld fronds. A contributing frond needs a recorded mover, a guest credit no earlier than its surviving join and at least 0.056 incremental energy saved for others while linked. The detector reads the **latest** qualifying guest on each contributing frond. It needs two movers, two guests and at least three seconds between guest ticks. The oldest surviving join must be at least ten seconds old. A guest or mover must be of a higher generation than the lowest-generation credited mover. Two movers of different generations can satisfy that last test.

Our [observer](../Tests/ShelterTiming/Trace.c) independently checks those conditions on each completed tick. It also follows [unchanged structures](Homes.md#what-counted). A change of membership, links, position, orientation, birth tick, placement revision or founding era ends that history. So does holding a piece. A guest credit counts here only if mover and visitor belong to the same era and the group stood unchanged across the credit tick. A return requires going more than 72 units from **every** member centre and qualifying again more than six seconds after the preceding visit. The repeated-use screen needs two different guests, a visit span of at least 30 seconds and a return. It can pass with a single credited mover. The camera can trigger without a return.

## Lasting use

By minute 12, 554 ordinary and 538 social seas had a repeated-use episode, a difference of −1.56 points [−7.57, +4.46]. Twenty-two ordinary and 28 social seas reached repeated use without a camera trigger. The longest unchanged group per sea averaged 275.2 and 275.7 seconds respectively. A long-lived structure can stand empty. A guest from a higher generation than the mover used a piece in an unchanged group in 988 ordinary and 978 social seas. The capped time to that first visit averaged 421.7 and 421.8 seconds.

At the milestone, 528 ordinary and 514 social structures had stood in their exact current form for less than ten seconds. The oldest join can survive a rearrangement. In 17 ordinary and 12 social seas the camera counted at least one contribution from an earlier founding era. We retained all these triggers. By minute 12 a guest had qualified at least 30 seconds after the trigger in the same unchanged episode in 137 and 144 seas respectively. Only 831 and 818 seas triggered early enough to allow that much follow-up.

From minute 12 to 30 the [original records](Data/9.0/Field/Confirmation/Field.csv) give a social change of −31.72 guest credits per sea [−96.25, +31.62] and −1.54 single-piece returns [−4.51, +1.39]. These are whole-sea totals. A return can involve the mover, and the group may have changed. We only traced unchanged groups through minute 12 across all 1,024 pairs.

**The two seas still waiting at minute 30 both had returning guests.** We selected these pairs from the original records and [replayed them through minute 30](Data/9.1/ShelterTiming/FollowUp.csv). Neither late sea ever had two qualifying movers in the same standing group of three or more, despite 686 and 319 guest credits respectively. The [204 same-era visits in unchanged groups](Data/9.1/ShelterTiming/Visits.csv) show how each first passed the repeated-use screen.

* In ordinary Sea 91795, #46 placed frond 18 at tick 4,658. Guest #55 qualified at 6,384, left the three-piece group at 6,412 and returned at 6,535. Guest #77 qualified at 11,238. Later #80 benefited from both fronds 149 and 18, **both placed by #46**. The sea reached 12 repeated-use episodes in half an hour.
* In social Sea 91925, #64 placed frond 144 at tick 11,375. Guests #93 and #148 used it in the same four-piece group. Three gaps between #148’s first four credits fell short of six seconds. Its return at 28,486, following a credit at 28,343 and departure at 28,386, completed the sea’s only repeated-use episode.

### Historical controls

The [8.3.1 replays](Data/9.1/ShelterTiming/Historical.csv) reproduced the ordinary [9.0 development rows](Data/9.1/ShelterTiming/Development.csv), including the count of 682 repeated-use episodes from the [8.0 study](Homes.md). These histories count once. The [separate comparison at 30 minutes](Data/9.1/ShelterTiming/Development30.csv) found 399 ordinary and 356 social episodes in the first 24 development seas, then 283 and 345 in the next 24. The direction changed between halves. Overall the change was +0.40 episodes per sea [−3.00, +3.98].

## Why identical terrain can give different opportunities

Every pair starts with matching world and height-grid checksums. Fronds appear 40 seconds after the first sustained landing. [The placement routine](../LumenCore/Core/materials.h) uses both the seed and the tick to choose their locations, shapes and initial moisture. A one-tick landing difference can change the entire bed of 192 fronds. Among the 1,023 pairs with both beds present by minute 12, 1,021 had different initial geometry checksums. In the two matches, Seas 91197 and 91613, only one arm qualified by minute 12, one each way.

The [layout experiment](../Tests/ShelterTiming/Beds.c) uses only the 48 development pairs, 71001–71048. Stop one tick before material appears in each world. On separate copies install each of the two naturally generated beds at the receiving world's own deposition tick. Keep its clock, terrain, coast, population, policies and random stream. With its own bed installed, the complete context must agree byte for byte after the first step and match the original checksums by minute 12. With the other bed, movement, births, later draws and placement histories can all change.

| Reached by minute 12 | Ordinary bed | Social bed |
| --- | ---: | ---: |
| Ordinary recipient | 41 / 48 | 39 / 48 |
| Social recipient | 42 / 48 | 40 / 48 |

Changing from the ordinary bed to the social bed caused six losses and four gains in each row. Averaged across recipients within seed, the change was −4.17 points [−14.58, +5.21]. At a fixed bed the social recipient averaged +2.08 points [−10.42, +14.58]. That recipient contrast changed from +14.58 points in the first 24 seeds to −10.42 in the next 24. Layout can change an individual result. These 48 pairs cannot explain the direction of the difference in the 1,024.

[All four combinations per seed](Data/9.1/ShelterTiming/Beds.csv) · [Contrasts for the two halves and all 48](Data/9.1/ShelterTiming/Crossed.csv). The donor is 0 for ordinary and 1 for social. In `ordinaryBed` and `socialBed`, change the recipient at fixed layout. In `ordinaryRecipient` and `socialRecipient`, change the layout at fixed recipient. `recipientMean` and `bedMean` average the corresponding contrasts within seed. They add to the observed `natural` difference. The recipient includes everything that happened before deposition, and the effect of the bed includes everything that followed it. The experiment cannot isolate the direct influence of a particular memory on grip.

## Reproduce

Use PowerShell 7, Node.js 24, MSVC x64 and a Windows SDK. The native runs used MSVC 14.44.35207, SDK 10.0.26100.0 and strict floating point. From the repository root, run the commands below. The first uses only Node.js and the checked-in evidence.

```powershell
node Tests/ShelterTiming/Report.cjs --check
./Tests/ShelterTiming/Run.ps1 -Mode Smoke
./Tests/ShelterTiming/Run.ps1 -Mode Study
./Tests/ShelterTiming/Run.ps1 -Mode FollowUp
./Tests/ShelterTiming/Run.ps1 -Mode Development
./Tests/ShelterTiming/Run.ps1 -Mode Historical
./Tests/ShelterTiming/Run.ps1 -Mode Beds
node Tests/ShelterTiming/Report.cjs --native
```

The [runner](../Tests/ShelterTiming/Run.ps1) uses one process at a time. All output stays under `Saved/ShelterTiming`. After interruption, `-Resume` can reuse complete per-seed rows with the same executable digest. Smoke uses Sea 709 and two development pairs including a reseed. Historical extracts the 8.3.1 bridge from Git. For the other modes, use the verified 9.0 bridge at `01462fd` or add `-Use90` to extract it from Git. [Validation](../Tests/ShelterTiming/Check.cjs) compares the world, tide and social checksums at 2, 10 and 12 minutes, and at 30 where replayed. The two versions of Sea 709 have separate ten-minute checks.

The [report](../Tests/ShelterTiming/Report.cjs) reruns the original field estimator on a copy and checks both 9.0 tables. Use `--lock` for that step and the original timing breakdown alone. Use `--native` to assemble replay results in `Saved/ShelterTiming/Results`. Differences are social minus ordinary. For continuous outcomes and within-seed averages of crossed contrasts, resample whole pairs with replacement 10,000 times, seed 90317, and take sorted draws 250 and 9,750. The [incidence table](Data/9.1/ShelterTiming/Incidence.csv) and individual binary contrasts retain the conservative paired binary bounds from 9.0. Intervals are per measure. The new comparisons are exploratory, without adjustment for multiple questions.

### Reading the data

* [Study](Data/9.1/ShelterTiming/Study.csv) contains one row per rule and seed at minute 12. `social=0` means ordinary. Times are ticks at 16 Hz, with zero for absent events. `initial`, `terrain` and `bed` are checksums of the initial world, height grid and first frond geometry. The numbered world, tide and memory columns give earlier checkpoints. A site’s identifiers belong to that replay. `siteEpoch` is the era of the trigger. `siteMixed` flags any retained contribution from a previous era. `siteYounger` requires a same-era guest of a higher generation than its own mover among the contributions present at the trigger.
* `firstReach` and `reach` use free-hand decisions showing material in reach, visible at tick end. `press` counts those with grip over 0.15. The hand rotates before contact and a held command can grip between decisions. `firstCarry` is an actual grip. `firstMove` needs ten units of displacement. `firstPlaced` requires releasing at least that far from the start. `firstBuild` is a link, `firstUse` a paid placement and `firstShared` a guest credit. `firstJoint` needs one contributing linked piece. `firstTwoHands` needs two recorded movers in a standing group of three or more, regardless of payment.
* `standingTicks` sums ticks across qualifying physical groups, including simultaneous groups. `longestTicks` measures the longest elapsed time between first and last observation. Open episodes stop at the cutoff. `still10` counts episodes reaching ten seconds. `stableVisits` counts same-era guest credits during unchanged episodes. `credited`, `multiple`, `returning`, `any30` and `homes` count episodes with any guest, multiple guests, a return, multiple guests over at least 30 seconds and the full repeated-use screen respectively. `firstYounger` records the first stable visit by a higher-generation guest than that piece’s mover. A higher generation need not imply descent.
* [Measures](Data/9.1/ShelterTiming/Measures.csv) gives means per sea. Rates marked `Per1000` use 1,000 Lume-seconds, summing population at the start of each tick. `After12` subtracts minute 12 from minute 30 in the original field records. [Milestones](Data/9.1/ShelterTiming/Milestones.csv) gives counts and mean seconds with missing times capped at 720 seconds, except `site30` at 1,800 seconds. `higher` and `lower` count positive and negative paired differences. A positive time difference means later.
