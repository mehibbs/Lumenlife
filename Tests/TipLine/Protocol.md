# Projected tip inheritance on rule 110

Frozen 14 December 2026 before reading projected histories. This is a study on
copies. The lives, admissions and exclusive deaths come from Endless Forms.
The terminal edits are projections. No grip, movement or survival outcome is
attributed to them.

## Inputs and controls

Replay historical seas 71001, 71038 and 71013 at rule 110 without intervention
through tick 28,800. Compare a plain history and one observed with the life
sink byte for byte at every step. Check the published rule 110 stops at 1,920,
9,600, 11,520 and 28,800 in the [growth audit](../../Notes/Data/11.0/Field/Growth/Audit.csv).
Run serially. Stop on a mismatch, missing admission, invalid transition or
incomplete observation. Keep zero counts and all rejections. Order examples
by admission tick, sea then serial. No extension or seed search for rare edits.
Use explicit constructed checks for unobserved branches.

## Inheritance

The single front root stays with the founding line. Key a terminal by sea,
era and originating serial. Within a sea the serial alone suffices for the
contact API. The root and terminal occupy separate namespaces. A founder has
one terminal keyed by its own serial. Buds inherit the same keys, including
the original source of a copy. A loss removes just one key. A later split
copies the remaining key and always has a fresh origin. A single terminal
owns the full area, a pair owns half each.

Use the 32-bit native mix with domain `0x54495001` (TIP/1). Mix seed XOR
domain, then XOR and mix in turn the epoch, parent serial, child serial and
draw ordinal. No ordinary draws. Each bud uses the following independent
ordinals in both arms.

* Ordinal 0 modulo 64 proposes a split on 0 and loss on 1. All other
  residues keep topology. Bit 6 selects the index to remove. Reject splitting
  two or losing the last terminal. No substitute proposal.
* Ordinal 1 modulo 16 proposes a half-spread step of −1 on 0, +1 on 1 and
  zero otherwise. Apply it to a resulting pair even after a rejected split.
  Reflect outwards steps at ±4. Each step is one eighth of current radius.
  Positive places the older key on the (−fy, fx) side. A solitary survivor
  always returns to zero.
* The unaltered duplication control suppresses just the dimension step on
  the splitting birth. Its descendants can still mutate. The change is
  silent in this projection when an accepted split or loss preserves zero
  separation. Report changed separation separately from physical effects.

Use the actual admission date even when a founder's modelled birth is
earlier. Clip queries to a completed prefix, withholding future admissions
and deaths. A restarted run has a different observer key and identical
historical draws. Check repetition, inheritance across consecutive links,
slot changes, extinction and replacement separately.
