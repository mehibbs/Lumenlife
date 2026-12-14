# A hand just short of a reed

At tick 5,504 in Sea 71038, Fenn closed a hand on empty water. Reed 55
was 0.00261 units outside the pickup radius. Give Fenn just Kit's inherited
reach on a copy of that attempt and the same reed falls 0.16628 units
inside. One tick later the real Fenn caught it, then let go at 5,507.

This is a recording on Working Shore, rule 100. There is a trap in showing
the difference. **By the end of tick 5,504 the hand has moved.** Its
clearance is already positive at +0.60561. An illustration based on
that frame would hide the miss.

## What was available at the time

The reader searches every free shaft on the unaltered pose. It chooses
the nearest and checks the same shaft again under each change, keeping
the other reeds and their owners in the search. No later pickup supplies
the target. At the action, the body has turned and has yet to translate.
The completed frame is a second observation. The current pressure must
exceed 0.15 for a free hand to attempt a pickup.

| Action tick | Nearest free reed | Pressure | Fenn | Kit's reach | Longer, narrower tip | Both changes |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 5,302 | 68 | −0.16264 | +0.93053 | +1.04049 | +0.58343 | +0.68900 |
| 5,504 | 55 | +0.21683 | −0.00261 | +0.16628 | +0.18571 | +0.34533 |

Values after pressure are pickup radius minus projected distance in
simulation units. At 5,302 every shape reaches the reed and the hand
stays open. At 5,504 the three changes each pass the distance checks
and select reed 55. Only the original action happened. The extra
instruction `d = +1/8` is a constructed change on a copy. It lengthens
the extension from the attachment as the animal grows, scaling pickup
radius by the inverse square root of the length factor. It is absent
from this family's genome. These comparisons hold the action fixed
and cannot predict a later meal or a change of policy.

[Preview.csv](Data/11.0/Field/Preview.csv) gives both poses and the
four settings. Phase 0 is the action and phase 1 the completed frame.
`source` is the source of reach alone, `winner` is the geometric choice
before checking pressure and zero means none. The timing of the two
comparisons was selected after observing the family.

A projected point can pass while the reed centre is too far away.
For [#52 at tick 5,254](Data/11.0/Field/Boundary.csv), try `d = +3/32`
at the observed action. Reed 178 passes the strict projection check
(59.283 < 59.369 squared units). The squared centre distance is 780.504
and the allowed maximum is 780.406. The native heading approximation
does not guarantee an exactly unit-length axis. Both tests matter.

## The actual family

| Lume | Born | Mature | First juvenile start | First adult start | Reach | Power |
| --- | ---: | ---: | --- | --- | ---: | ---: |
| Uma #46 | 2,263 | 2,782 | None | 3,854 on 76 | 0.29344 | 0.57375 |
| Kit #51 | 3,978 | 4,495 | 3,992 on 81 | 4,665 on 87 | 0.32005 | 0.64496 |
| Fenn #56 | 4,978 | 5,496 | 5,303 on 68 | 5,505 on 55 | 0.30752 | 0.68547 |

All three had four pairs. All five first pickups still selected their
actual reeds when using only the parent's reach. Another juvenile
attempt shows a loss. At 4,403 Kit caught reed 176 with 0.29223 units
to spare. Substituting Uma's reach left a gap of 0.07713. The
[seven action records](Data/11.0/Field/Cases.csv) include the previous
position, action heading, finite shaft, contact, pressure and load
charges, and release. The final row comes from a different sea.

**A reset changes who can act.** In Sea 71013 the [last original
line](Data/11.0/Field/Loss.csv) ended when #53 died at 7,816.
All 30 original lines were lost. Replacement founder #67, born at
7,745, first appeared at 7,864 and already gripped reed 136. The reed
had existed since 3,937. The reader reconstructs the founder's entry
position on a scratch copy and marks the unavailable previous frame
with −1. A child born after movement cannot pick up on its birth tick.

**A grab can disappear immediately.** In Sea 71038 #57 grabbed reed
182 and died at 8,326. The native grab and its cost count. It contributes
no retained start. A grip held across maturity also contributes no
second start.

## How often can a player find a family?

The [protocol](Data/11.0/Field/Protocol.md) counts first retained pickups
on either side of maturity. A qualifying youngest must have both.
Both elders must have started their first adult grip before their next
link in this chain was born. All three must be nonfounders from the same
era with equal pair counts. The first adult pickups must fit within 4,800
ticks. Each qualifying youngest counts once. Related cases can overlap.

| Elapsed minutes | Buds | Buds with both starts | Qualifying youngest | Seas with a triple |
| ---: | ---: | ---: | ---: | ---: |
| 2 | 557 | 0 | 0 | 0 / 48 |
| 10 | 3,458 | 1,158 | 302 | 38 / 48 |
| 12 | 4,628 | 1,873 | 529 | 42 / 48 |
| 30 | 16,231 | 8,534 | 3,206 | 48 / 48 |

The first triple finished at tick 5,505, the median first completion
was 7,224.5 and the last was 15,467. At 30 minutes the mean within-sea
fraction of buds with both starts was 51.38%. For triples it was 18.99%.
The [block results](Data/11.0/Field/Blocks.csv) give each sea equal
weight. Dividing pooled counts gives a different answer.

Of 8,562,774 free-hand attempts at positive closing pressure above 0.15,
153,513 grabbed a reed and 153,454 retained it. The mean retained fraction
was 1.92% per sea. The [per-sea records](Data/11.0/Field/Opportunities.csv)
include all misses. On 2,831 attempts a death removed the heading before
the completed frame. Effort identifies the attempt and the haul records
any pickup. These attempts have no independent geometric classification.
On 49,176 observed misses at least one occupied reed passed both distance
tests. Rates with no attempts are blank. The native grab count and
pressure cost include attempts on the last tick of a life.

## Independent checks

The [reader](../Tests/BlueprintField/Reader.c) steps a single unmodified
Working Shore context with active lab counters and the native tick receipt.
It reconstructs shaft positions from the previous frame or a new instance's
origin. Each new owner excludes that shaft for the remaining movers. The
[search](../Tests/BlueprintField/Pickup.h) scans all slots and resolves
equal distances in native traversal order. The [second pass](../Tests/BlueprintField/History.cjs)
rebuilds reach and power from the birth key, tracks releases, sums elapsed
hold ticks and checks which offspring actually had 120 seconds of scheduled
follow-up. The survival and offspring counts include early deaths.

The [audit](Data/11.0/Field/Audit.csv) matched 192 archived checkpoints
plus 12 local recording stops checked against a [plain replay](Data/11.0/Field/Plain.csv).
The survey covered 17,821 admissions. Movement plus signalling is total
cost. The `allGrip` and `allLoad` columns are already included. The older
`gripCost` and `loadCost` columns count only ticks ending held.

In the short five-arm comparison in 71001, rules 3 and 100 first
differed physically at 4,170 and in random state at 4,755. Historical
fixed and marker controls 10101 and 10102 agreed physically on every tick
through 4,800 despite different inherited records. See the [ten paired
comparisons](Data/11.0/Field/Differences.csv). Zero means no difference
seen by that cutoff.

The [independent calculation](../Tests/BlueprintField/Margins.cjs) matched
all [45 original rows](Data/10.0/Field/Margins.csv) and [405 allocation
rows](Data/10.1/Field/Margins.csv) across the two blocks and their union.
For 100 against 3, effective original founder lines and ever-empty incidence
at both horizons and shelter incidence at minute 12 all remain unresolved.
For 101 against 100, the intervals show losses beyond the thresholds
in food and births at minute 10 and shared shade at minutes 10 and 30.
These historical observations cannot establish a benefit from a new rule.

## Reproduce

Use PowerShell 7, Node.js 24 and MSVC with the Windows SDK. The first
command runs the short fixtures and archived comparisons. The second
runs the serial rule 100 survey in a new directory. The third checks that
directory again without advancing any sea. Choose a fresh tag for a new
survey. Output is under `Saved/BlueprintField`.

```powershell
./Tests/BlueprintField/Run.ps1
./Tests/BlueprintField/Run.ps1 -Phase Replicate -Tag History100
./Tests/BlueprintField/Run.ps1 -Phase Check -Tag History100
```

The reproduction used reader `b5f3f5db6de107015c2b67119586933f40986ff5`
with the v10.7 native core, MSVC 14.44.35207, strict floating point,
Windows SDK 10.0.26100.0 and Node 24.22.3. The complete run produced
10,807,519 bytes of CSV. The raw LF files can be checked by SHA-256.
`Lives.csv` gave `1d3a44f8fcc9bf2491355bb43a58bd545c647c1aae5a52ba695d7200e3a86c93`
and `Starts.csv` gave `f65d114444821ed1817628a5ed1785216b43f3ccd4b13ffd2057bd45da9a376e`.
