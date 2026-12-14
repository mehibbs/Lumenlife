# Can two contacts change a carry?

Frozen 14 December 2026, before the split trials. The parent is Endless
Forms rule 110 at `b5a625f98dc18d4c4cf4d39b9330c660820f379a`. These are
short, descriptive tests on copies. A fork, a change in reach and changes
to rotation, strain or stability are all anticipated.

## Enrolment and replay

* Replay 71038, 71001 and 71013 without nudges. Check the [rule 110
  stops](../../11.0/Field/Growth/Audit.csv) at tick 1,920. Through tick
  4,700 use the first six new pickups retained at tick end per sea,
  ordered by tick then native haul order. Add Sea 71038 #47 at 3,857
  on 157 and #52 at 4,699 on 111 once each, including the recorded miss.
  Keep repeated actors and empty seas. At most 20 starts. These are known
  seas, with no independent field replication.
* A start is one opportunity on the turn that actually happened. Require
  the free hand, pressure above 0.15 and a free target. Read
  `ll_blueprint_step` on a copy from the preceding tick. Keep sensed
  candidate, post-turn pose before translation, competing reeds with
  earlier owners, target identity and completed hold distinct. Check
  against the ordinary step byte for byte. Preserve rule, seed, era,
  serial, birth, tick, reed slot, born, revision, grip tick and pair.
  No run-up, retries, replacement of a failed approach or later re-grabs.
  A different winner is a switch and fails the specified carry.
* **Held motion** uses the parent's recorded post-contact body position,
  heading, stage, pressure and external load schedule on each tick,
  beginning with the pickup tick. Keep the reed's own motion continuous.
  Record the native trajectory even after release. End on death. Compare
  only the first grip. The imposed path can do work. It measures a
  response to that path, without inferring voluntary behaviour.
* **Free behaviour** restarts each comparison from the same pre-tick
  context. Intervene on the focal hand at pickup after the turn. Let the
  game run its own movement, controller, sensing, learning, energy,
  contacts, links and release on disposable copies. Keep rule 110 sensory
  anatomy and inherited state. Change only pickup and pulling geometry
  for this attempt. Never reseed or synchronise diverged worlds by ID.
  Verify unaltered one-tip and coincident continuations against the parent.

## Comparisons

Use one front pair, one motor, one shaft. Use native centre and strict
axis limits, distance then native reed order then stable tip key. Lock
the primary through release. The two keys are 1 and 2. Split contact
area equally before length adjustment. Test coincident copies and
half-spreads 1, 2, 3 and 4 eighths of the initial body's radius at
pickup, scaling with the current body thereafter. Reflect key placement
with the layout. The largest spread is the primary example. Report the
other three separately. Never choose spread after looking at success.

* With the split, pull through both contacts only while the second bears
  on that shaft. Keep power fixed. Compare with the same primary alone at
  its actual reduced share and alone at equal total force allocation.
  Report the fraction used separately from displacement.
  Force here refers to actuator allocation. The resultant depends on
  the individual strains. No alignment term or extra closing command.
* Single tips use **all nine** growth instructions, −4 through +4 in
  units of 1/32. For held motion cross each with native reach and 0.03,
  0.50, 0.97, and native pressure and constant 0.16, 1.00. These stronger
  alternatives can change material and effort. They bound a finite grid,
  not the continuous parameters. Pressure controls pickup, release and
  cost in rule 110. It does not multiply the spring. For free behaviour
  use the nine instructions with native reach and unconstrained decisions.
* This gives 108 single-tip rows per held start and nine per free start.
  Add one coincident and 12 separated rows to each, for 121 and 22
  respectively. Keep labelled alternatives even if inputs coincide.
  Check native pickup and all nine one-tip instructions against
  `ll_blueprint_step`. Check the ordinary energy ledger on copies.

## Fixed physical cases

Use the adult body, growth, reach and power of #47 at the recorded pickup.
Translate its centre to (900,600) facing +X. Use the single tip's target
as the origin of the layout. Place an unowned, stationary, unworn shaft
with wetness 0.75. Hold the number of links fixed as an imposed load.
Test all 162 combinations below, with no other shafts in the pickup set.

| Variable | Fixed values |
| --- | --- |
| Shaft angle to initial heading | 0, π/4, π/2 |
| Centre relative to origin in axial and left-normal coordinates | (0,0), (−0.75 half-length, 0.20 radius), (0,0.90 native pickup radius) |
| Half-length, width, links | (14,6,0), (20,8,1), (27,10,3) |
| Path | Rest, straight at 0.10 radius/tick, left turn at 0.10 radius/tick |
| Reflection | Original and reflection across the initial heading |

Pressure is 0.8. For the turn, start at zero on tick one and advance
heading 0.06 radians per tick thereafter. Translate along that heading
before each solve. Reflect the whole stroke, shaft and tip order together.
Stationary cases test settling and failure to travel. Initial extension
error can move a reed even without body movement.

Reserve **four new constructed layouts** until the development checks
pass. Use angle −π/3, centre (0.60 half-length, −0.35 radius),
half-length 23, width 7, two links, 0.11 radius/tick and turns of
−0.04 and +0.04 radians/tick, each with its reflection. Keep this
separate from the development table. No retuning or extra starts on
failure. A new layout is not a new sea.

## Outcome and stops

Success requires the same primary and shaft held at the end of all 16
ticks **and** final net shaft-centre displacement at least the starting
body radius. Compare squared distances without tolerance. Report pickup,
switch, held ticks, release reason, secondary bearing ticks, displacement
in radii and absolute wrapped angular change from the initial shaft angle
in radians. Angular change is error against keeping that orientation.
Retain partial results through the first miss, switch or release.

Record effort through the last attempted tick, including that tick's
charge before release. Grip costs 0.011 × max(0,pressure)² / 16.
An acquired load adds (0.028 + 0.022 × links) / (16 × (0.66 + 0.58 ×
power)). Use each term once. Held rows are scheduled charges, free rows
are native debits. Do not use these as total metabolism or a fitness score.

Count both directions of change against the recorded one tip. Separate
access from movement after a common pickup. Check both masks and whether
any single alternative succeeds on each start. Retain ties. Flag
continuous differences only beyond 1e−6 × max(1,|a|,|b|). Stop on missing
records, invalid geometry, budget overrun, incorrect release, disagreement
in pickup classification, cost or neutral replay. Record corrections and
rerun the affected checks from their common starting point.

Keep all denominators by sea and layout, including failures. Mirror pairs,
multiple arms and repeated attempts are dependent. A reason to investigate
live mechanics would need an effect after common pickup surviving the
force controls and the strongest simpler comparison, repeated in both
directions of the mirror and on reserved layouts, with matching evidence
in free behaviour. Otherwise keep a study on copies. No estimate of
prevalence, evolutionary benefit or unanticipated function.
