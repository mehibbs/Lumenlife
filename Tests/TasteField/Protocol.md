# Rule 112 comparison with the frozen histories

14 December 2026. Use only the trajectories from the [mixed field
study](../../Notes/MealField.md). No new comparison arm, nudge, seed
or changed food policy. The question is whether the production reader
recovers the study trajectory and receipts that led to the same totals.

Before observing production, verify the SHA-256 and length of each of
144 trace files against [the archive](../../Notes/Data/11.2/Field/Traces.csv).
Build three cumulative byte streams at each of the 192 checkpoints,
using little-endian 32-bit integers and single-precision floats.

* In serial order, take every admission's ID, era, admission tick,
  biological birth, parent, allocation, parental allocation and
  exclusive death if reached. Do not carry the next death back in time.
* In arrival tick then slot order, take birth tick, slot, generation,
  creation era, native type, source, profile, composition in thousandths
  and original XY. Record final tick, reason, pushes and last XY only
  for items that have ended by this checkpoint. Each living item gets
  zero in those fields. Pearl records have zero source and profile.
* In actual contact order, take tick, ordinal, eater era, slot, light
  birth and generation, creation era, profile, source, part A, actor,
  actor birth, allocation, contact XY, pre-meal energy, ordinary offer,
  applied offer, absorbed energy and final energy. Recover raw float
  values from the original nine significant digits. After a bite use
  the native single-precision sum of pre-meal energy and credited gain,
  with cap 122. No tolerance on identity, order or credit bits.

Check rule 112 world, tide, social, physical body bindings, light
generations, RNG, population, births, deaths, grips, energy and costs
at ticks 1,920, 9,600, 11,520 and 28,800. Keep the new rule hash
separate from 110. Normalise only the rule field on a detached copy
of the growth block for the historical instruction hash. Retain both
actual checksums. The research sidecar includes observer information
and a different layout. It is not a production save checksum.

Check completed frame order against the native picture, every actor
against its life and receipt counts, and each food instance against
its original generation and composition through movement and expiry.
Compare the two receipt interfaces before final-frame compaction.
Start Sea 71038 with 30 founders. Include #32 at 696, 1,001–1,002 and
1,192–1,193, and the -1 eighth line #32 → #40 → #48. At tick 1,001
save a native byte snapshot on a copy. Check continuation through
the first subsequent birth (#35 at 1,075) and the later inheritance.
This exercises the native checkpoint boundary only.

First run 71001, 71038, 71013 to 9,600. Require all six stops and
the dated sequence. Before a full replication pin the pilot executable
and resource limit. Keep the same reader and 71001–71048 through 28,800,
with pilots counted once. Stop on the first missing or different record,
changed physical hash, stale identity, unexplained metadata, invalid
state or missing coverage. Keep failed checks. No interpretation of
ecological benefit follows from reproducing a trajectory.
