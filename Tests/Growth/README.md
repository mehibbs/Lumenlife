# The same reed

Run `./Tests/Growth/Run.ps1` with MSVC and the Windows SDK. The script builds an unchanged rule 100 reference and an instrumented copy with strict floating point. It writes the binaries, temporary source copies and six result tables under `Saved/Growth`. No player save is involved.

[The helper](../../LumenCore/Core/growth.h) uses one target at the front pair. Its scale is `1 + stage × d`, where stage grows from zero at birth to one at maturity. At the same body radius the length forward of the hips times the squared contact radius stays constant. The test tries all nine values of `d` from −4/32 to +4/32. Zero gives the original target and pickup radius bit for bit.

## What happened in Sea 71038

We followed #46 → #51 → #56 in era 1 through tick 5,507. A first pickup requires a new grab still held at the end of its tick. Carrying through maturity adds no second event. All five reeds were born at tick 3,852 with revision zero at pickup.

| Lume | Born | Mature | First juvenile pickup → release | First adult pickup → release |
| --- | ---: | ---: | --- | --- |
| Uma #46 | 2,263 | 2,782 | None | 3,854 → 3,932 on reed 76 |
| Kit #51 | 3,978 | 4,495 | 3,992 → 4,017 on reed 81 | 4,665 → 4,743 on reed 87 |
| Fenn #56 | 4,978 | 5,496 | 5,303 → 5,351 on reed 68 | 5,505 → 5,507 on reed 55 |

`Poses.csv` separates the preceding completed frame, the post-turn target at pickup and the completed pose after the pull. `Swaps.csv` replays both the preceding turn and the pickup turn of each event. It changes only the expression of reach to the parent's birth value, or only the expression of `d` on the actor's own reach. The full native context must agree before the change, including the decisions, random stream and ownership of every shaft. The neutral replay must reproduce the original completed context.

The gap is distance to the projected shaft axis minus pickup radius in world units. Negative values fall inside that radius. Pickup also requires pressure above 0.15, an available shaft within the centre bound and victory over any nearer eligible shaft. At tick 5,302 Fenn's gap was −0.930527 but pressure was −0.162636. At 5,504 Fenn pressed hard enough and narrowly missed. The next tick all tested forms caught reed 55. All five recorded pickups kept their original reed under every swap.

| Tick, actor and reed | Change on copy | Gap before → after | Grab before → after | Grip effort in both | Carry effort before → after |
| --- | --- | ---: | --- | ---: | ---: |
| 5,504 · #56 · 55 | Kit's reach | +0.002613 → −0.166285 | Miss → hit | 0.000032324 | 0 → 0.001654731 |
| 5,504 · #56 · 55 | +1/32 | +0.002613 → −0.046377 | Miss → hit | 0.000032324 | 0 → 0.001654731 |
| 4,503 · #39 · 133 | +1/32 | −0.114258 → +0.063855 | Hit → miss | 0.000029948 | 0.001848175 → 0 |
| 5,505 · #56 · 55 | +1/8 | −0.963874 → −1.081439 | Hit → hit | 0.000032324 | 0.001654731 → 0.001654731 |

`Attempts.csv` includes every free, above-threshold press in this clip. The recorded hand made 116 grabs in 7,349 attempts. With +1/32 the same poses gained one and lost three, with +1/8 they gained eight and lost nine. Parent reach gained seven and lost eight. The shorter forms each selected a different reed once. `Matched.csv` contains the first gain and loss of each alternative verified on single-tick copies. These repeated presses in one recording describe opportunities. Rule 100 carries no growth instruction. These trials cannot establish transmission, subsequent meals or a population advantage.

### Two boundary checks

The exhaustive reader projects every available shaft without using the native bins. It checks the strict squared-distance test and the inclusive centre limit of half-length plus pickup radius separately. A tie goes to the earliest grid cell, then the highest slot in that cell. Exact tangency fails.

At tick 5,254, #52 with +3/32 had a projected distance of 7.699532 on reed 178 against a pickup radius of 7.705161. The native direction vector had length 1.000793. The centre was 27.937494 away against a limit of 27.935757. Rule 100 rejects that candidate. The test retains this discrepancy with projection alone and checks that the complete predicate agrees with native selection.

## Fixed controls

`Loads.csv` covers two to four pairs at half growth and maturity. Ground codes 0–4 mean water, waterline, level ground, uphill and downhill. Load codes −1 through 3 mean grip disabled, a free press, a light reed, a light reed with one link and a heavy reed with three links. The same load produced the same travel and single effort debit across instructions. The anchor and torque changed. Shading is disabled to isolate effort.

`Stationary.csv` pins the body and records scheduled material effort. Fixed ages at rest produced no shaft motion. From half growth through maturity, the shaft moved 2.069397, 2.748901 and 3.428345 units at −1/8, zero and +1/8 with the same grip and carry charges. Alternating release and recapture 150 times produced no net motion in this layout and still incurred carry effort. These checks cover the tested inputs only.

For a neutral comparison, retain the recorded rule and use the same-reed reach swap on a disposable copy. Label any nonzero growth example as modelled.
