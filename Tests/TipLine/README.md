# Projected study of tip inheritance

Run `./Tests/TipLine/Run.ps1` with PowerShell 7, MSVC and the Windows SDK.
The [C and C++ reader](../../LumenCore/Core/tip_line.h) applies the
[projection](Protocol.md) to the actual genealogy of three rule 110 replays.
The native animals all had **one** terminal. The extra tips never affected
their encounters, decisions, reproduction or deaths.

## Follow one copy

Start in Sea 71013, era 2. Founder #79 first appears at 7,864, nine ticks
after its modelled birth. Follow #79 → #130 → #141 → #146. The [dated
transcript](Transcript.csv) includes every link from there to #316.

| Tick | Birth or transmission | Projected terminals |
| ---: | --- | --- |
| 11,984 | #146 | Original 79 |
| 12,465 | #146 → #154 | Copy 154 shares the centre with 79 |
| 13,434–20,684 | #154 → #171 → #180 → #186 → #203 → #224 → #252 → #282 | Both keys persist at zero spread |
| 21,506 | #282 → #292 | Signed half-spread reaches −1, one eighth of a radius per side |
| 22,497 | #292 → #308 | Original 79 is lost. Copy 154 moves to the centre and keeps its source 79 |
| 23,216 | #308 → #316 | One terminal, still 154 |
| 23,641 | #292 → #321 | A sibling of #308 retains 79 and 154 at −1 |

On a separate branch, #154 → #194 at 14,862 rejects a third terminal and
still changes half-spread to −1. In Sea 71001, #277 → #297 at 24,755
loses the copy instead. The original 28 remains at the centre.

## What the checks cover

| Sea | Buds | Splits | Silent splits | Losses | Rejected splits | Rejected losses | Spread steps |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 71001 | 319 | 4 | 3 | 1 | 1 | 6 | 9 |
| 71038 | 447 | 6 | 5 | 0 | 0 | 8 | 1 |
| 71013 | 339 | 4 | 4 | 1 | 2 | 3 | 25 |

The earliest split is Sea 71038 #20 → #36 at 1,081 with a +1 step. The
unaltered duplication control gives the same two keys at zero. The first
silent split is #59 → #83 there at 7,325. The first later spread step on
an existing pair is Sea 71013 #103 → #115 at 9,044. The ±4 boundaries are
covered by constructed cases. These three histories cannot establish a
physical advantage or a population effect.

The run writes all rows to `Lives.csv`, native checkpoints to `Stops.csv`
and selected examples to `Transcript.csv` in a fresh `Saved/TipLine` subdirectory.
The transcript includes eventual exclusive death dates for checking the whole
record. For earlier dates use the cursor query. A zero key is unused. The
`from` columns name the source key at duplication and stay zero for originals.
The independent dimension step may coincide with a topology proposal.

## Read a slice

Allocate one stable 32-byte `LLTipLife` per possible admission. Call
`ll_tip_line_init(&line, rows, capacity, seed, run, LL_TIP_LINE_MUTABLE)`
with a fresh nonzero observer run ID. Keep the disposable world and its
`LLTipLineWatch reader = {&line, world}` together. Pass `ll_tip_line_sink`
and `&reader` to `ll_lives_init` and `ll_lives_step`. After each successful
batch call `ll_tip_line_finish(&line, &history)`. Discard interrupted runs.

`ll_tip_line_count(&line, run, cursor)` returns the last visible ID, or −1
for an unavailable date or run. Query IDs from 1 through that limit using
`ll_tip_line_query(&line, run, cursor, id, &event)`. The query clears its
output on failure. A death of zero means no recorded death through the
cursor. Check `event.parent` at the child's admission for the preceding keys.
The [slice test](Pilot.cpp) compares each dated result from short batches
with the completed genealogy read at the same cursor.
