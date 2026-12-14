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

## Pilot admission

Native source `168d35f98ff9ed5dee8d8574f70e7e4c87c4c25b`. Strict C11
float build with active research counters, MSVC 14.44.35207 and SDK
10.0.26100.0. The three pilot seas matched all six stops, 318 lives,
4,579 allocations and 2,654 ordered meals. Use the successful executable
unchanged for one serial pass. Stop at 19½ minutes, 4,095 admissions,
16,384 allocations or 16,384 meals in one sea. The physical source
and all expected records remain unchanged.

| Input | SHA-256 |
| --- | --- |
| Frozen reference | `1fef02f87de09078335ebe9fc5e9e3f8fb8994693e276c10f54e76ba7269dec6` |
| Executable | `32ca95ba6b375920e77fde4ec9b4c88018f24ffd72bb2f0d4ce871450a9488b0` |
| Pilot stops | `dcc74e1980603d8bc5902ae74ce3077aa332ab85215740ea86edc98b2b37f013` |
| Family | `03f36255b4702611b26de46b49cb51198cab0fce51e7450edb11156477d355f0` |
| Meals | `861dae83fc9b2a39671fe93764545cf2c89c2d4e8beeb1e2dcf7d403b14e1d28` |
