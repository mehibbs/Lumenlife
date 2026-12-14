# What Survives

**A reed came back to the same neighbour after 692 ticks apart. Its shade helped another Lume. The place still had cover while the two pieces were apart.** We could verify a useful addition in ordinary Sea 71012. Neither this history nor Finn's release in Sea 71003 established restoration of a lost service.

## Two ordinary histories

The [timeline](Data/10.5/Renewal/Timeline.csv) pairs each completed tick with the preceding tick. Coordinates are native world units, angles are radians and 16 ticks make a second. Actor serials and frond numbers have separate meanings. The actor's birth tick and the frond's birth tick, placement revision and mover travel with each observation. On a death row the position comes from the loss event. An absent actor has no position. The world and tide hashes let the [native reader](../Tests/Renewal/Timeline.c) check the same dates against uninterrupted play.

### Finn held a different frond

In Sea 71003, Finn #105 picked up #118 at 9,410. Still holding it, he qualified as a guest at #27 at 10,132 and returned at 10,638. The original four-piece group included #115. At 12,585 Finn reached his age limit. His grip released #118, which joined #115. All three earlier links survived. The [release record](Data/10.5/Renewal/Changes.csv) reports age and a native repair, with no drop in grip pressure. Finn's last decision was one tick earlier.

Guest #148 was born at 12,917. Across 13,881–13,894, shade saved 0.15570 energy. With #118's shade removed, #8 still saved 0.09677. The difference was **0.05894**. In the [separate wear comparison](Data/9.6/Continuity/Handoff.csv), retaining both fronds but removing the wear reduction left #118 with 0.05225 credit. A death release can have a measurable effect long after the mover has gone.

### A connection breaks and returns

| Tick in Sea 71012 | Observation |
| ---: | --- |
| 7,357–7,980 | #52 placed frond #124 and died at 7,662. #61 joined #130 to #45 at 7,938 and adjusted #130 again at 7,980. |
| 8,686 and 9,853 | Guests #64 and #62 qualified on #130. The second tick identifies the [first repeated-use location](Data/9.6/Continuity/Locations.csv). |
| 10,632–11,773 | #61 died. #98 was born at 10,885, moved #130 at 11,397 and provided shade used by its child #109. |
| 11,856–11,995 | #114 placed #130. #98 gripped it at 11,988. The #130–#45 link was present at 11,994 and absent at 11,995. |
| 12,243–12,686 | #98 released #130 far away, then picked it up again at 12,249. #109 joined #154 to #45 and #132 at 12,508 and died at 12,613. At 12,686 the strongest shade for #98 came from #45, saving 0.01947. |
| 12,687 | #98's grip pressure fell below the release threshold. #130, revision 6, rejoined #45. Both fronds were born at 3,953. |
| 13,210–13,216 | Guest **#124**, born at 12,561, qualified on #130. This Lume and #98 share ancestor #68. #98 descends from neither original maker. |

The [seven guest steps](Data/10.5/Renewal/Shade.csv) saved **0.06994**. Both comparisons gave zero shade on those steps. One switched off only the added frond's shade. The other retained the earlier group, ageing the partner with its former links and wear. The moved frond's previous centre lay beyond the 72-unit search radius throughout. Each comparison uses the real movement inputs and the same other cover. It describes the immediate cost of these steps. A freely moving alternative guest could have taken another route.

To establish restoration we also need an earlier guest opportunity that demonstrates lost function before the final grip. A broken connection, a quiet interval and a change of occupants cannot establish that. The [9.6 comparison](Continuity9.md) remains intact. Its 13 ordinary and 11 social pairs yielded six and three historical renewal leads. No pair had both close natural matches. In social Sea 71012, the pair midpoint was empty for 2,122 ticks and the circle at #95 for 2,067. Seven physical pieces survived. Neither circle measures the connection in the ordinary sea.

## Adding a piece at a time

The [controlled course](../Tests/Renewal/Placement.c) begins with three loose, wet fronds. A prescribed hand path pulls #2 into #1. Another Lume walks through the shade and earns 0.07283 credit. On a copy of that pair the mover handles #3. A matched copy leaves #3 where it was. The guest follows the same route in both. Targets and grip pressure are supplied by the fixture. The native simulation determines pickup, haul, rotation, release, binding, wear and costs.

Ordinary translation requires 10 units of centre movement. The isolated rule 105 experiment also accepts less centre movement if rotation alone displaces a tip by at least 10 units. It measures the shorter chord between equivalent shaft orientations at a fixed centre. A flip end for end contributes zero. There must be a new wet contact, an available socket at each end and evidence that the other piece stayed put since pickup. Prior breaks and worn-out pieces exclude the extra path.

| Second addition near the guest | Centre movement | Tip movement from rotation | Credit after 16 steps | Credit after 32 steps | Energy saved over leaving #3 alone |
| --- | ---: | ---: | ---: | ---: | ---: |
| Pull at centre | 12.99 | 0 | 0.05341 | 0.11487 | 0.16109 |
| Straight pull at tip | 10.48 | 10.01 | 0.04177 | 0.07540 | 0.12167 |
| Curved pull at tip, binding bypassed | 9.82 | 10.70 | 0 | 0 | 0.09267 |
| Same curved pull, binding enabled | 9.82 | 10.70 | 0.04669 | 0.08617 | 0.13243 |

The first 16 steps fell short of the 0.056 threshold. The longer check extends the same route to 32 steps. The rotated loose reed already reduced the cost. The joint added **0.03976** over that same unbound pose. Native credit compares the placement with alternative shade and the prior pose, so it answers a different question.

The [18 comparisons](Data/10.5/Renewal/Placement.csv) include matching pulls at the far end. Each side had one fresh contact opportunity. The far addition saved zero on this guest route. The hand's link input reports the nearest shaft's existing links, even when the held piece is touching a neighbour. In a separate check, 24 small alternating releases made 12 contacts. Their tip travel summed to 72.75 units. None qualified individually, no placement or credit accumulated and wear never decreased. These tests establish what the mechanics allow under prescribed movements. Purpose and learning remain open.

## How often did a turn offer a new joint?

The census followed the same Working Shore histories under rule 100 and a copy of 105 with extra bindings bypassed. It used 28,800 ticks per sea. At each candidate tick a disposable copy tested binding from that common state. The four checkpoints per sea matched the [10.4 controls](Data/10.4/Crossings/Field.csv), including the random state. The [pilot](Data/10.5/Renewal/Pilot.csv) includes 71001–71004 once and a separate Sea 709. The [remaining seas](Data/10.5/Renewal/Census.csv) complete the two previously studied blocks.

| Release test | 71001–71024 | 71025–71048 | Both blocks |
| --- | ---: | ---: | ---: |
| All releases | 74,472 | 78,765 | 153,237 |
| Centre moved at least 10 | 42,763 | 41,369 | 84,132 |
| Both movements below 10 | 31,526 | 37,165 | 68,691 |
| Centre below 10 and tip at least 10 | 183 | 231 | 414 |
| No unheld peer touched | 114 | 175 | 289 |
| Wetness, sockets or an existing bond ruled out a new joint | 34 | 34 | 68 |
| Prior break or wear | 30 | 19 | 49 |
| Stationary partner unverified | 0 | 2 | 2 |
| Already touching at pickup | 3 | 0 | 3 |
| **Fresh binding on the copy** | **2** | **1** | **3** |

The last six rows partition the 414 turns by the furthest condition reached by any peer. Of these turns, 331 involved an unlinked moving piece and 406 had a living mover at release. Eighty shared their tick with another release. No enabled copy changed which opportunity qualified. Sea 709 had four candidates in 1,676 releases and zero new bindings. The [pilot turns](Data/10.5/Renewal/Turns.csv) and [additional turns](Data/10.5/Renewal/AdditionalTurns.csv) retain the failures.

All three [six-second comparisons](Data/10.5/Renewal/Guests.csv) began with byte-identical copies. Only the release tick bypassed the extra binding in the control. Both then used rule 105. Credit attribution stops at any change of member, holding, pose, revision or link.

* In 71010 at 9,375, #87 joined #192 to #158. The moving frond already had a link. The six-piece group lasted five further unchanged ticks.
* In 71024 at 7,895, #75 joined #154 to #89. The pair lasted all 96 ticks. The two trajectories differed by 7,907. On #80's eight actual exposure steps at 7,972–7,979 the bound pose saved 0.10500 energy and the unbound pose 0.08477. Restoring just the unbound endpoints at those positions attributes **0.02022** to the joint. The peak native placement credit was 0.01059.
* In 71038 at 9,109, #86 joined #30 to #45. The two-piece group lasted five further unchanged ticks.

No guest reached 0.056 on these new placements during an unchanged episode. Two cases had only two pieces. A qualifying 9.6 shelter needs at least three. This census measures opportunities on the original histories, with short copies for consequences. It cannot predict prevalence in freely evolving rule 105 seas. Tip binding remains a research experiment.

[Reproduce the checks](../Tests/Renewal/README.md)
