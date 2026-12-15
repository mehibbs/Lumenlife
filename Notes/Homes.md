# Who came back to the shelter?

[Historical study · Use the original simulation to repeat these tests](EarlierStudies.md#reproduce-the-historical-runs)

In Sea 71003, **Finn used shade from two distinct structures and came back to both**. Three Lumes from two founding lines benefited from both structures after the two credited movers had died. Observation can establish that those trips happened. Whether Finn remembered the route is an open question.

[First survey](Data/Homes/Survey/Seas.csv) · [Repeat](Data/Homes/Repeat/Seas.csv) · [Study code](../Tests/Homes/) · [Previous shelter study](Study5.md)

## Two places on one shore

One frond that Xyla #49 placed at tick 4,968 remained linked to three other pieces. Another that Oz #63 moved at tick 8,230 was part of a separate three-piece structure. Xyla died at 8,267 and Oz at 8,516. Both structures were stationary together from tick 9,449 to 12,584, **195.94 seconds**. The credited fronds were #27 and #8. The other five had no recorded qualifying placement at that time.

| Tick at 16 Hz | What the replay shows |
| ---: | --- |
| 10,132 | Finn #105, founding line 24, received enough incremental shade from #27 to qualify for a visit. |
| 10,238 | He was over 72 units from all four piece centres. |
| 10,375 | A visit qualified at #8. |
| 10,538 | He was over 72 units from all three pieces of that structure. |
| 10,638 | Another visit qualified at #27. |
| 10,915 and 10,943 | Hazel #118, founding line 6, used both placements. |
| 11,584 and 11,596 | Echo #112, also from line 6, did the same. |
| 11,899 | Finn qualified again at #8. |

These are the ticks when a visit went over the energy threshold. A crossing can occur after arrival. [Positions and energy](Data/Homes/Survey/Walk.csv) · [Physical links](Data/Homes/Survey/Pieces.csv) · [All candidate visits](Data/Homes/Survey/PairVisits.csv)

The matching example from the second cohort is **Sea 71028**, ticks 18,344–21,260. The two structures stood 82.15 units apart for 182.25 seconds. Nia #232 and Leo #304 used frond #78 placed by Gemma #87. Sella #218 and Elowen #295 used cover from #87 placed by Grove #85 or #16 placed by Bina #191 at the neighbouring structure. All three credited movers died before that overlap. Several pairs from this sea were in the same neighbourhood at different times. Counts of pairs cannot be read as counts of independent settlements.

[Second walk](Data/Homes/Repeat/Walk.csv) · [Pieces](Data/Homes/Repeat/Pieces.csv) · [Visits by identity](Data/Homes/Repeat/PairVisits.csv)

## What counted

The baseline was the wild 8.0 core at `c74969d580c4208f0c65eccb40f0236a6927bdf1`. The simulation has a physical shade calculation and a camera milestone. The milestone records the first qualifying group in the entire run and remains set. The study independently tracked every stationary linked group on every completed tick. Its tests did not feed back into the animals.

- **Visit.** Read the native [materials rules](../LumenCore/Core/materials.h). A recorded visit requires 0.056 cumulative incremental energy saved by a qualifying placement. This takes account of alternate cover and the piece's prior position. It excludes many ordinary passes and does not subtract the cost of construction. A guest is a user other than the recorded mover. Require both to belong to the same founding era. We retained all 156 other-era guest visits in the raw counts but excluded them from the social screens.
- **Shelter episode.** A connected group of at least three unheld fronds has to keep its exact members, links, positions, angles, origin ticks and revision numbers. Hauling, any move, split, merger, replacement or new era ends the episode. Require the same stationary episode before and after the qualifying visit tick. A small movement can split a much longer history of local use. A shelter can remain intact without recorded visitors.
- **Return.** The same guest must first qualify, then be more than 72 units from every piece centre for at least one intervening tick, then qualify again in this episode more than six seconds after their preceding visit. The two uses can be on different pieces in the same structure. This is stricter in some respects and broader in others than the native single-piece return counter.
- **Primary measure.** Count episodes with two or more distinct guests, at least 30 seconds between the earliest and latest guest use and at least one return. In the files, `homes` means only that this screen passed.
- **Nearby pair.** Look for two qualifying episodes with centres at most 144 units apart, physically unchanged together for at least 60 seconds in the same era. Inside their common interval, each must have at least 30 seconds of guest-use span and the two together must have at least two original guest lineages. The guest count and return requirements apply to the whole episode. A particular return can fall outside the overlap. We rank examples by the shorter of the two use spans inside the overlap, then by physical overlap, seed and episode IDs. The examples were selected from ordinary worlds for illustration.
- **First camera location.** Separately follow that original location within its era. Count guest uses of placed piece centres within 96 units even when the structure changes. Require at least two credited movers, two founding guest lines, a guest-use span of at least 120 seconds and a repeated guest who went beyond 144 units and qualified again more than six seconds after their prior local use. Report gaps over 60 seconds including the leading and trailing gaps. An interval without a qualifying use may contain other activity.

The repeated-use screen does not test preference for a place over other available sites. The pair screen cannot establish simultaneous residence, deliberate collaboration or village building. Even a later new placement with credited use in the same area can be an accident. Common routes, terrain, concentrated food, birth position, evolving bodies and local density are plausible contributors.

## Paired development runs

Each seed ran for 30 simulated minutes with usual learning, the hand weights frozen and grip disabled. Seeds 71001–71024 were examined first. After examining the first results, we repeated the unchanged design on 71025–71048. Both cohorts consist of previously studied worlds. We kept all extinctions, empty time and incomplete episodes at the cutoff. There were **144 wild runs and 72 simulated hours**. Separate checks and the historical example are excluded.

| Outcome | First 24 usual | First 24 hand frozen | Next 24 usual | Next 24 hand frozen |
| --- | ---: | ---: | ---: | ---: |
| Seas with a camera milestone | 24 | 24 | 24 | 24 |
| Stationary episodes | 15,715 | 16,269 | 18,188 | 19,321 |
| Episodes with any returning guest | 665 | 494 | 477 | 449 |
| Episodes passing the primary measure | 399 | 278 | 283 | 248 |
| Seas with at least one such episode | 23 | 23 | 24 | 23 |
| Nearby pairs | 8 | 2 | 5 | 3 |
| Seas with a nearby pair | 4 | 1 | 2 | 3 |
| Seas passing the camera location screen | 13 | 13 | 14 | 16 |
| Child visits after the mover died | 740 | 651 | 613 | 656 |
| Further descendant visits after the mover died | 1,908 | 1,609 | 1,487 | 1,420 |

**The initial difference weakened.** In the first cohort ordinary worlds had 5.04 more qualifying episodes per sea than worlds with frozen hand weights, with a descriptive paired 95% interval of +0.92 to +9.08. The difference in the repeat was +1.46 [−2.33, +5.33]. Per 1,000 Lume-seconds the corresponding differences were +0.073 [+0.004, +0.138] and +0.026 [−0.039, +0.089]. These results do not establish a consistent advantage from hand learning.

The second cohort also had fewer births under usual learning, −16.88 per sea [−33.79, −1.96], while the first had +26.00 [−4.75, +62.04]. Both differences in nearby pair counts were uncertain. All 48 no-grip worlds recorded zero placements, stationary groups and guest uses. Grip suppression also removes grip and carrying costs. Freezing the hand stops reinforcement and imitation writes to three hand outputs that affect grip, turn and pace. Main learning, movement and mutation continue. A whole-world comparison includes changes in descendants, population size and subsequent encounters.

The four reseeds in the ordinary worlds initiated new founding lines. Across the ordinary worlds, 905 distinct children qualified for 1,353 visits after their own parent's death. Further descendants accounted for 3,395 such visits. Kinship requires an unbroken parent chain. The observation is a benefit from an earlier physical placement. It cannot by itself show cultural transmission. At the first camera locations, 45 of the 48 ordinary seas had at least one gap over a minute.

Each sea gets equal weight. The intervals use 10,000 deterministic paired bootstrap samples of whole seeds, taking sorted draws 250 and 9,750 counting from one. Counts in the table pool observed events. The repeated cohorts are reported separately. Comparisons are exploratory and there is no correction for multiple outcomes. Few positive pairs make the binary comparisons particularly uncertain.

[Initial contrasts](Data/Homes/Survey/Comparisons.csv) · [Repeat contrasts](Data/Homes/Repeat/Comparisons.csv)

## Reproduce and inspect

Use PowerShell 7, Node.js 24, Visual Studio 2022 C++ and a Windows SDK. The run used MSVC 14.44.35207 with C11, optimisation and strict floating point, and Windows SDK 10.0.26100.0. Each worker has its own process. From the project root run the following commands.

```powershell
./Tests/Homes/Run.ps1 -Smoke
./Tests/Homes/Run.ps1 -Workers 2
./Tests/Homes/Run.ps1 -Repeat -Workers 2
```

The native tests are standalone and the game is untouched. Results go under `Saved/Homes` in Smoke, Survey or Repeat. Add `-AnalyseOnly` to process an existing run. Both cohorts check archived world and tide hashes, births, deaths, founding era and final population. The classic 306 regression checks Vika's death, Alea's use and the 12-minute state. A synthetic graph checks departures, movement, replacement, composition and era boundaries. A separate native replay checks the chosen two structures through every overlapping tick and their sea's final hashes.

- [Seas](Data/Homes/Survey/Seas.csv) and [repeat](Data/Homes/Repeat/Seas.csv) give the full seed manifest. `uses`, `shared`, `returns` and `repairs` are native counters. `guestVisits` excludes earlier eras. `afterDeath` requires strictly earlier recorded death. `bodyTicks` sums post-step living counts. `credited`, `multiple`, `returning`, `sharedReturns` and `any30` count stationary episodes with any guest, two guests, a return, two guests plus a return, and two guests plus 30 seconds respectively. `overlap` counts episodes with two guests qualifying on one tick. `postMakers` requires at least two credited movers who all died before the final guest use.
- [Shelters](Data/Homes/Survey/Shelters.csv) and [repeat](Data/Homes/Repeat/Shelters.csv) list the qualifying episodes. Start and end are inclusive completed ticks. Duration and use spans are differences between ticks divided by 16. A final episode still open at the cutoff is censored. `retired` applies the same test as `postMakers` and counts only movers whose placements qualified. `settlements` counts [nearby pairs](Data/Homes/Survey/Pairs.csv), also in the [repeat](Data/Homes/Repeat/Pairs.csv). The same shelter can occur in several pairs.
- [Locations](Data/Homes/Survey/Locations.csv) and [repeat](Data/Homes/Repeat/Locations.csv) measure the first camera neighbourhood. `changes` counts distinct credited versions placed after the camera tick. `quiet` counts intervals over one minute with no qualifying guest use. An absent site is marked with tick zero.
- [Examples](Data/Homes/Survey/Examples.csv) and [repeat](Data/Homes/Repeat/Examples.csv) give first examples per category and the first return of the longest-use qualifying episode. `kin` counts parent links to a dead mover and is zero outside that test. Both cohorts include the same 306 reference separately. Walk files sample one position per four ticks, adding visit ticks, selected departures and visible endpoints. An absent actor has no row. `frond` records a threshold event on that tick, including those elsewhere in the sea, and zero means none. Pieces list one-based links. Zero is an empty link or no credited mover.
- Each run also writes local full-resolution life, visit and component records. The summary tables can be regenerated without a player save.
