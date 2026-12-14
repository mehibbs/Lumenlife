# Following the same food in production

In Sea 71038, #32 first absorbed a grain at tick 1,002. The inherited
allocation was −1 eighth. The grain paid 10.0446 energy. A fleck at
tick 1,193 paid 9.8282. At these two contacts, balanced digestion would
have paid 9.9364 each time.

The new rule follows the [free study](MealField.md), where the credit of
every meal could change subsequent behaviour. Animal #32 ate its
**second grain at 1,188**. A recording that only projects new values on an
unchanged life can have a different date. Use the matching rule for the
rest of the story.

## The recording

| Completed tick | Actor | What the frame shows |
| ---: | ---: | --- |
| 0 | #29 | Balanced founder among 30 animals and 58 food items |
| 1 | #29 | One fleck and 9.8876 solitary energy |
| 696 | #32 | Child of #29, starting at 46 energy with allocation −1 |
| 1,001 | #32 | No solitary meals yet, 35.3142 energy |
| 1,002 | #32 | One grain, 45.3257 energy |
| 1,075 | #35 | First subsequent birth, from #12 with balanced allocation |
| 1,188 | #32 | Two grains, 20.0892 energy absorbed from grains |
| 1,192 | #32 | Still two grains and no fleck |
| 1,193 | #32 | One fleck and two grains, 58.5082 energy |
| 1,401 | #40 | Child of #32 with the same −1 allocation |
| 2,833 | #48 | Child of #40, still at −1 |

The [completed frames](Data/11.2/Taste/Family.csv) and [meal
receipts](Data/11.2/Taste/Meals.csv) answer different questions. At
1,002 the mouth received slot 162, generation 2, created at 872.
Energy immediately before the bite was 35.2811. Movement and signals
had already cost energy since 1,001. At 1,193 the fleck came from
slot 69, generation 1, present since tick zero. Energy just before
contact was 48.6800. Use the actual return from the gain function when
accounting for food.

A disposable copy saved all native context bytes at 1,001. Ordinary
stepping from that snapshot reproduced the world with receipts enabled
byte for byte at every tick through 2,833, including the births of #35,
#40 and #48. This tests native continuation. Player save files and the
clock's disk loader require separate checks.

## What matched

All 192 checkpoints matched across 48 seas, with 1,382,400 steps on
production rule 112. The full run used the sealed pilot executable at
`ebbad55367a04fe4d9a59694388ac237780254ae`. The comparison recovered
17,128 lives, including 15,568 buds and 15,216 deaths.

| Production records | Count |
| --- | ---: |
| Flecks, grains and pearls allocated | 105,943 / 105,517 / 20,095 |
| Items already gone by their first completed frame | 4,187 |
| Reed pushes | 114,678 |
| Flecks and grains eaten | 79,972 / 79,540 |
| Solitary contacts with zero credit | 15 |

The reader matched all 159,512 ordered meal records, including credit
bits, across these prefixes. Those are the same previously studied seas.
This establishes production parity within the tested scope. It adds no
independent evidence to the [unresolved ecological margins](MealField.md#what-remains-uncertain).

## What the reader compares

The [reference table](Data/11.2/Taste/Reference.csv) was frozen before
the first production pilot. Its three SHA-256 columns cover cumulative
admissions and exclusive deaths, food allocations and final dispositions,
and ordered individual meal records. The source files were checked against
the [original trace digests](Data/11.2/Field/Traces.csv). The reader
uses native single-precision values for coordinates, offers, gains and
balances. An item that survives the cutoff has no future disposition in
that prefix.

The [native reader](../Tests/TasteField/Replay.c) advances one unnudged
tick with `ll_taste_step`. It compares food identity and exact credit
with the shore receipts in original order, then checks the completed
`ll_taste_frame` against the picture and accumulated per-actor totals.
A light can arrive and disappear before a completed frame. For a
solitary meal, the allocation counter and receipt preserve its identity.
Pearls have no solitary profile. A push retains the creation era and
generation even across a population reset.

### The metadata difference

The [production checkpoints](Data/11.2/Taste/Stops.csv) use rule 112.
The field experiment used rule 110 with a separate research record.
Their rule hashes are 1221723141 and 655854939 respectively.
The growth hash includes that rule identifier. The reader takes a copy
of the growth block, substitutes only the earlier ID and checks that
`referenceGrowth` recovers the historical digest. The live context is
untouched. `blueprintHash` retains the actual production value.

The production `tasteHash` covers its native catalogue, item tags and
per-animal allocation and totals. The study's `sideHash` also covers
observer-specific data such as the run ID and encounter history.
The reader retains these separately. Both histories agreed on the
world, tide, social, physical body bindings, light generations, random
state, birth counts, contacts, movements and accounting.

## Reproduce

The [protocol](../Tests/TasteField/Protocol.md) identifies the sealed
inputs, compiler and stop conditions. From a checkout containing the
reader and its tables, the first command checks the pilot histories
and stored results. The second checks only the stored tables.

```powershell
./Tests/TasteField/Run.ps1
node Tests/TasteField/Check.cjs Archive
```

A full comparison reuses the binary tested on the three pilots.
Use fresh output tags for the first two commands. The last command
checks the raw production stops in the tagged folder.

```powershell
./Tests/TasteField/Run.ps1 -Phase Pilot -Tag ParityPilot
./Tests/TasteField/Run.ps1 -Phase Survey -PilotTag ParityPilot -Tag Parity
./Tests/TasteField/Run.ps1 -Phase Check -Tag Parity
```

The original 144 field traces are needed only to reconstruct the
reference table from its inputs. After reproducing the earlier
[free histories](MealField.md#recheck-the-evidence), pass their raw
directory to `node Tests/TasteField/Reference.cjs Saved/MealField/MixedField`.
