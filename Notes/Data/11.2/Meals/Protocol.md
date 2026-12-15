# One meal on matched copies

14 December 2026. Fixed-input pilot v1. Parent is the unmodified rule 110
of v11.0 (`b5a625f98dc18d4c4cf4d39b9330c660820f379a`). Use only the
previously examined seas 71001, 71038 and 71013, in that order. Start
at initialisation with 30 founders, 16 ticks per second and no nudges.
Stop at 9,600 ticks, with an intermediate check at 1,920. The unit for
reporting is one sea. Keep every solitary contact including repeat eaters,
deaths, saturation, swept items and replacement founders. Report empty
cells as missing where a denominator is required. No fresh material,
population effect estimate or decision about a playable rule.

## Supply and sweep checks first

Run a plain native world and a separately compiled observed one in
lockstep. Require byte equality at initialisation and after every step,
including decisions, energy, ordinary RNG and growth. Match both stops
to the [11.0 audit](../../11.0/Field/Growth/Audit.csv). Fail on missing,
inconsistent or incomplete observations, stale keys, a failed replay
placement, a budget mismatch or a neutral difference. No extended run
or replacement sea. Report a missing example instead of changing the
sample. Keep constructed tests separate.

Record attempts and successful allocations at the native allocator. Only
after allocation and generation increment, split the solitary supply
using the [11.0 catalogue](../../../../LumenCore/Core/food_catalogue.h).
One item per success. Hold the actual slot, birth, generation, creation
era, position, trajectory, consumption order, feeding site and gross
energy fixed on each copy. Reject any light that cannot be placed.
Keep pearls separate. Check every winning sweep against the pre-move
position, immutable item and native post-move key. No second feeding
pass. An uneaten single expires on tick `16 × (floor(born / 16) + 87)`,
including after repeated pushes. Reconcile arrivals with consumption,
expiry and remaining stock, including moved items at the horizon.

## Conversion comparison

Use one balanced source, two hidden sources with identical nutrition,
then the equal-probability mixed table (90% and 10% component A),
then the seeded overlapping 75/25 and 25/75 patch table and its
counterbalance. Test a nonconsecutive third source supplying 50/50
alongside the original two. Use no sensory change. Compare balanced
digestion, an unexpressed inherited marker, expressed allocation and a
separate founding variation control. Project both birth histories onto
the same realised genealogy. Every founding era starts at zero in the
first history, or with a symmetric draw from −8 to +8 in the second.
Use a dedicated DIG/1 key (seed, era, parent, child, ordinal zero).
At a bud decrease one unit on low nibble 0, increase on 1, otherwise
copy. Reflect at ±8. Divide units by eight for signed allocation g.

For every actual pre-meal input use the exact native ordinary offer.
Ceiling is habitat-adjusted base × 1.21. Room is the smaller of
ordinary and ceiling minus ordinary. Add strength × room × g × (2p − 1)
for component A fraction p. Return ordinary directly for neutral inputs.
Primary strength 0.5, controls 0 and 1. Exchange composition, then
allocation, in isolation. Keep fang and scavenging, prior energy, terrain
and already paid costs fixed. Require native credit and teaching,
one debit at the feeding point, one removal even on zero gain and
no recycled remainder. Check exact neutral results and swapped signs.
Allow 0.00001 energy units per contact for reported real-number identities
only. Record gross, base, ceiling, ordinary, offered, absorbed, lost to
saturation, unconverted and fertility debit in separate columns.

Primary observation is the signed change in **absorbed** energy against
ordinary at the same automatic contact. Tabulate positive, negative and
zero counts for each sea, with the earliest case of each sign in native
order. Require both directions on matched inputs to describe a trade-off.
Keep cap-limited or zero-room cases, and include constructed starts at
120 and 122 even if absent from the histories. Discard the copies after
each meal. No later policy, exposure, fitness or adaptation follows from
summing these one-meal differences.
