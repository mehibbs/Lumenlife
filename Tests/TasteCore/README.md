# Rule 112 native checks

Run on Windows with MSVC and a Windows SDK.

```powershell
./Tests/TasteCore/Run.ps1
./Tests/TasteCore/Run.ps1 -Frozen
```

Each command uses a fresh directory under `Saved/TasteCore`. The first
builds the reference DLL with the [meal patcher](../MealCore/Patch.ps1)
from this checkout. The second exports just the inputs of the reviewed
study at `9599316819df4835498236972e090ef75a2927a6` and builds the
reference there. That option requires the commit locally. Both compile
the same native candidate with strict floating point.

## Comparison

The DLL runs rule 110 with the active digestion intervention and lab
counters. The candidate runs the new rule directly, without research
hooks. They start separately at 71001, 71038 and 71013 with no nudges.
Every tick through 9,600 must agree on world bytes including decisions
and movement, RNG, terrain, tide, shore receipts and growth. The two
rule words and the receipt rule are normalised for this comparison.
The only other difference allowed is the designated taste storage.

The test compares the food frame to the study's surviving items and
the picture order. It verifies lifetime counts and energies by serial,
including zero gains, using the study's actual credits. It checks each
offer, ordinary alternative, received amount, feeding location, birth,
creation era, slot and generation before any death or compaction. Reed
pushes retain their allocation keys. A separate unobserved step from
each of 75 trusted in-memory checkpoints must produce identical bytes.

[Stops.csv](Stops.csv) pins the 1,920 and 9,600 checks. The
[active rows](../MealCore/Expected.csv) give the independent physical
targets. The blueprint hash includes the rule word, so `blueprint` is
the reference checksum and `liveBlueprint` is the native 112 checksum.
`taste` covers the additional rule 112 state. The pilot accounts for
2,654 solitary contacts and 2,117 pushes. In Sea 71038 at tick 1,002,
#32 received 10.04460 in place of an ordinary offer of 9.93642.
These are implementation checks on three known histories. They make
no population safety or preference claim.

## Runtime boundary

[LumeTaste.h](../../Source/ThirdParty/Lumen/LumeTaste.h) is included
by the public core header. Keep the run identity and the other native
checksums with the taste checksum. A valid older rule returns success
and zero for `ll_taste_hash`. Only rule 112 provides a frame or a
one-step taste receipt. Use the frame with the same completed picture.
Pearls occupy their normal indices with no source or profile. A light's
creation era and a living actor's era can differ.

For one tick on a disposable copy, pass an `LLTasteTick` and optionally
an `LLShoreTick` to `ll_taste_step`. Check the return and completeness
before reading rows. `ordinary` and `offered` are pre-cap amounts.
`absorbed` is the gain function's return. The same receipt can remain
valid after the actor has died on that tick. The simulation stores no
receipt history.

Taste uses 11,168 bytes of mutually exclusive social storage. The
2,837,384-byte context, 2,607,084-byte world, previous rule layouts and
original hash domains remain in place. The two-profile catalogue is
uniform. Validation can check source keys without recovering an item's
original coordinates. A spatial distribution would require a different
rule and origin contract.

The [boundary fixtures](Bounds.inc) exercise replacement founders with
older lights still present, paused same-tick reuse, a full pool, death
after a meal and invalid metadata. Opening checks compare 17 older rules
through 16 ticks. The test never loads arbitrary checkpoint bytes.
