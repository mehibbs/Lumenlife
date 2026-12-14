# Checking a second contact on an unchanged sea

14 December 2026. Freeze before the first run. This is a descriptive
check on previously studied material. The native parent is rule 110 in
v11.0, `b5a625f98dc18d4c4cf4d39b9330c660820f379a`.

## What counts

* **Observed** means an unmodified native action, admission or departure.
  Read every tick, including deaths, replacement eras and regrown reeds.
  A free attempt requires reeds, enabled pickup, an empty hand and pressure
  strictly greater than 0.15 after turning, before translation. Include
  earlier owners in order. Keep same-tick releases among grabs but exclude
  them from starts retained through the end of the tick. Check haul at its
  own pose, after movement and separation. Preserve missing and zero counts.
* **Projected** means a deterministic alteration on an observed input.
  Rebuild one bounded split/loss proposal per bud at probability 1/32,
  equiprobable signs, with no redraw on rejection. Track spread separately,
  in signed eighths of body radius from −4 through +4. Preserve tip keys
  across copies, mint a new key from the splitting child's serial, reset
  spread on loss. Keep all admissions in era and serial order, including
  dead lines. Count unchanged transmissions through two successive buds
  separately from a new split, a silent duplicate, a visible difference,
  a rejected edit and a loss. Retain each sea's first examples by tick,
  then serial, without selecting on survival. Compare every projected
  record with the candidate after its keyed draw contract is available.
* **Constructed** means altered inputs, including deliberate tangency,
  overlapping or crossed shafts, reversed keys, mirroring, stationary or
  displaced anchors, end stops, linked loads, saturated torque and releases.
  These are controls only. Every split on a native input is still a
  projection. Neither split motion nor structural inheritance occurred in
  the native history.

## Comparisons

For every attempt check all shafts against the inherited single and sweep
the nine single growth instructions from −4/32 through +4/32 at the same
reach, stage, orientation, pressure and availability. Separately compare
each nonzero absolute half-spread 1–4 at the inherited growth. The two
signs exchange tip identities. Check both signs with keyed controls.
Use the projected instruction on its actual carrier as a separate series.
Keep first hits, misses, two contacts on the winning shaft, a pickup only
with separation, a lost pickup, and a switch of winning shaft distinct.
Count whether any of the nine singles can grab **anything**, and whether
one can touch the **same** shaft even if it loses to another. This is a
finite range at fixed reach, with no inference about stronger alternatives.
An encounter counts once per comparison regardless of the number of tips.

Use native float order, the unnormalised heading, the inclusive squared
centre bound and the strict squared segment boundary. No tolerance for
classification, IDs, offsets outside a finite shaft, tie order (distance,
native cell and reverse slot order, then lower stable tip key), proposals,
release or hashes. For continuous results require finite values and
absolute error at most `1e-6 * max(1, abs(x), abs(y))` per scalar. Check
two to four limb pairs, stage 0–1, length scale 7/8–9/8, conserved
extension times squared pickup radius summed over positive area shares,
and the exact original response for one or coincident tips.

Keep the primary anchor fixed until release. Recheck the other tip on
that shaft only. Check the native strain limit `(22 + 25 * power)^2`,
pressure below −0.14, death, bounded centre, wear in [0,1], angular
increment within ±0.175 radians, decay 0.48 angular and 0.43 linear once.
Resolve a single shared spring budget `(0.16 + 0.21 * power)/(1 + 1.48 * links)`
and moments from signed offsets. Check the sum of force magnitudes against
that spring times the largest acting displacement and the net torque
against the sum of individual moment bounds before clamping. Compare active
contact, the same total force on the primary and the weaker primary alone.
Never add a second carry debit. Compare native single pulls and each
candidate mode on constructed inputs and on matched native inputs.
No 16-tick capability claim follows from a one-tick check.

## Sampling and stopping

* First verify the two historical seas 71001 and 71038 to 9,600 ticks
  with no interventions. Include 71038 #47 on reed 157 at 3,857 through
  release at 3,894 and #52 at 4,699. Use one CPU process. Check the native
  outputs against the [archived audit](../../Notes/Data/11.0/Field/Growth/Audit.csv)
  and [births](../../Notes/Data/11.0/Field/Growth/Inheritance.csv). Use
  observed post-turn inputs, never final-frame substitutes. Compare
  projections to independently supplied candidate implementations only
  after the reference checks. Pin the successful binary before extending.
* A full replication comprises 71001–71024, then 71025–71048 at 16 Hz
  through 28,800 ticks each, 1,382,400 native steps. Record cumulative
  stops at 1,920, 9,600, 11,520 and 28,800. Count pilots once in the
  full set. Keep all seas, including empty cells and every zero-opportunity
  sea. Use equal sea weights for rates, giving informative and total seas
  separately. No new seeds, pooling of arms or significance tests.
* Stop on the first disagreement, nonfinite value, missing data, unexpected
  history change or resource limit. Diagnose before a repeat. Record any
  change in assumptions and keep pilot outcomes exploratory. Do not extend
  a run in search of a positive result. This cannot measure selection,
  ecology with a split enabled, lasting improvement or a new function.

## Candidate contract before comparison

After the two-sea standalone check, add the following checks on the
reviewed helpers (`b9cd3f7` and `7df94ee`). Their header-only code
supplies the **reported** values. Recompute the expected values from raw
inputs independently. The first native check used no candidate helper.

* Apply [TIP/1](../TipLine/Protocol.md) ordinal 0 modulo 64 for topology,
  bit 6 for loss, and ordinal 1 modulo 16 for spread. Verify both the
  mutable and unchanged-duplication arms. Read the whole lineage through
  the cursor and on either side of each admission and exclusive death.
  As an additional, previously identified panel fixture check Sea 71013
  through 28,800 for the era 2 chain 146, 154, 171, 180, 186, 203, 224,
  252, 282, 292, 308. Keep this separate from the two short pilots.
* At every free attempt check the actual single, four spread comparisons
  and the mutable projection on its observed pre-grip inputs. With each
  winning anchor check the second point at pickup and the response of
  all four modes to the same pose. This is a hypothetical immediate pull.
  Also verify actual single and coincident pulls on the observed haul
  pose. Equal force applies the exact resultant at the primary, muted
  keeps its own share and full assigns all stiffness to it. Supplying an
  absent second contact must never add force. Include signed zero on the
  axial anchor. Reject a difference in stored native float bits.
* Stop at 25 minutes for the single serial historical survey. Limit the
  reader to 4,095 admissions per sea. Count every previously seen sea
  only once. Keep the pilot, fixture and full outputs separate.

## Historical admission

The contact header now includes `f74d5e8`, which rejects invalid poses
and a hand already holding another shaft. The signed-zero and input guard
updates preceded the first candidate comparison. No outcome definitions
or tolerances changed. C11, MSVC 14.44.35207, SDK 10.0.26100.0, strict
floating point. Use the successful pilot binary unchanged. Each checkpoint
must match the reference numbers embedded from the two pinned archives.

| Pilot input or output | SHA-256 |
| --- | --- |
| Executable | `a84b40ae09960eff3662acb888c1a51b2885eda00d9984f97c30d6bef08d44ec` |
| Audit | `f6acaec5ef3a1b7bcd1d51cc4179f801828017a9541cb5325e3f8c4b42006c86` |
| Family | `7d86db9d108bfa8adb6ebc9a5291e105186794947de3559ee39f3629bf284581` |
| Projection | `427a5c8239aad4d10013a458c1f803c0cc00d170beb1a3fbc2ee488bdfe40f19` |
| Encounters | `7c78bf4c2a31077db8d579d02f3674023098bb350003ba8f7cdd6d8b2f548af1` |
| Spread | `22dc3bdcd63e0f8c338c7b0a2bbe97e9b4d000c6cc17a72222e7f71bcf421fe3` |

The two short pilots had 70,692 free attempts, none with separated
projected tips. The longer 71013 check had 30,862 such attempts, 187
double contacts and 557 lost pickups at the same poses. No full-history
outcomes entered the pilot.
