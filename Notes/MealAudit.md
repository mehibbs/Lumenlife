# Two bites at the same mouth

At tick 6,412 in Sea 71001, #62 reached two solitary lights at once. The
first filled its energy store. The second disappeared and depleted the
habitat even though #62 gained nothing from it. Counting only positive
meals would erase that second contact.

This [independent audit](Data/11.2/Audit/Protocol.md) replays rule 110.
The light positions, contacts and credits are observed. Flecks, grains
and inherited digestive allocations are **projections on those records**.
Each energy comparison starts at the actual balance just before that bite.
The next bite uses its own recorded balance. The controller received no
new signal.

## Which lights were available?

The [contact table](Data/11.2/Audit/Contacts.csv) counts available singles
twice. At mouth entry, after separation, `nearby` counts lights strictly
inside the ordinary vision distance at this pose. `reachable` counts the
subset strictly inside the automatic feeding radius. `beforeNearby` and
`beforeReachable` repeat the counts immediately before this removal.
An earlier bite in the loop can change both. Ten of 2,475 contacts had
different counts at these two points.

| Sea and tick | Eater | Slot and generation | Projected label | Entry nearby / reachable | Before bite | Actual credit | Projected credit |
| --- | ---: | --- | --- | ---: | ---: | ---: | ---: |
| 71038 at 979 | #29 | 150 · 1 | Fleck | 6 / 1 | 6 / 1 | 9.8876 | 9.8876 |
| 71038 at 1,002 | #32 | 162 · 2 | Grain | 2 / 1 | 2 / 1 | 9.9364 | 10.0446 |
| 71038 at 1,193 | #32 | 69 · 1 | Fleck | 5 / 1 | 5 / 1 | 9.9364 | 9.8282 |
| 71038 at 4,894 | #50 | 295 · 4 | Grain | 4 / 1 | 4 / 1 | 10.7579 | 10.7579 |
| 71001 at 6,412 | #62 | 231 · 3 | Grain | 14 / 2 | 14 / 2 | 7.4039 | 7.4039 |
| 71001 at 6,412 | #62 | 46 · 2 | Fleck | 14 / 2 | 13 / 1 | 0 | 0 |
| 71013 at 7,864 | #59 | 93 · 5 | Grain | 27 / 2 | 27 / 2 | 15.9690 | 15.9690 |
| 71013 at 7,864 | #59 | 19 · 4 | Fleck | 27 / 2 | 26 / 1 | 15.9690 | 15.9690 |

At #62's mouth there were six flecks and eight grains, with one of each in
reach. Slot 231 came first in native grid order. The second bite saw six
flecks and seven grains, with only the fleck in reach. The first bite took
the balance from 114.596077 to 122. The second made no new demonstration.
These counts measure opportunity. An earlier decision used its own pose and
could have registered a different light or the scent of remains.

## Follow the identities

* **Family.** Founder #29 was admitted at tick zero. Child #32 was born
  at 696. The projected allocation moved from zero to −1 eighth. Another
  grain at 1,187 falls between the two selected comparisons. The [dated
  diet](Data/11.2/Audit/Diet.csv) therefore includes two grains and one
  fleck by 1,193. Counts include zero-credit contacts.
* **Movement.** #50 moved slot 295 with reed 8, born at 3,852, revision 2.
  All 30 pushes occurred between 4,861 and 4,890. The offer at 4,894 rose
  from 15.9512 to 16.0067 on the copy. Both credits stopped at the cap.
  A different light in 71013, slot 189 generation 3, expired at 9,504,
  one tick after its 131st push.
* **Replacement.** #59 entered era 2 at 7,864 with modelled birth 7,714.
  Both lights at its first contact came from era 1. They were created at
  6,577 and 6,805. Across this sea 98 solitary contacts crossed the era
  boundary. The eater's ancestry always starts in its own era.

## What balances

The [three ledgers](Data/11.2/Audit/Totals.csv) account for 4,228 solitary
arrivals. Of these, 2,475 were eaten, 1,490 expired and 263 remained.
The 420 pearls produced 82 shared meals, 272 expiries and 66 remaining
items. Both participants have separate credits for each shared meal.
The audit checks remains, incoming and outgoing gifts, raw drain debits
and the smaller amounts actually credited to recipients. At 1,567 in
71001, #16 gave energy to #3 and then lost energy to #3 before dying on
that tick. Payments precede the exclusive death boundary.

The [profile comparison](Data/11.2/Audit/Profiles.csv) reassigns the same
items from the original creation keys. Hidden labels with equal nutrition
give the original credit at every meal. In the three-source control, 649
contacts with source 49157 and 178 with source 17 share balanced profile
2909. All 827 give the original credit. The mixed comparison gives 318
higher credits, 304 lower and 1,853 ties. These are isolated comparisons
on three known histories. They cannot establish preference, reproductive
advantage or safety in a changed sea.

## Reproduce the audit

Run `./Tests/MealAudit/Run.ps1` with PowerShell 7, MSVC, the Windows SDK
and Node. The [native observer](../Tests/MealAudit/Audit.c) reads a scratch
build alongside an untouched interpreter. It checks all world bytes for
28,800 steps, reconstructs candidate order, checks the habitat footprint
and compares every transfer and gain with its native balance. [Stops](Data/11.2/Audit/Stops.csv)
gives component hashes, RNG, FNV-1a over the complete context and the
separate history at 76 dates, including six archived growth checkpoints.

The [second reader](../Tests/MealAudit/Check.cjs) rebuilds the supply
draws, allocations, pushes, contact opportunities and meal arithmetic
without the catalogue or digestion helpers. It checks earlier cursors and
rejects altered identities, reordered bites, stale runs, mismatched hashes
and changed amounts. Each run retains its raw tables and both logs in a
fresh `Saved/MealAudit` directory. [SHA-256 digests](Data/11.2/Audit/Digests.csv)
cover all nine full traces with LF line endings.
