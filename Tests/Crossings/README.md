# Footing through a shallow channel

Run `./Tests/Crossings/Run.ps1` from the repository root with the [Windows native tools](../../Notes/Build.md#build-on-windows). The executables and output stay in `Saved/Shore104I`. The default checks use constructed inputs. [The isolated rules](../../LumenCore/Core/footing_step.h) call [the query](../../LumenCore/Core/shore_footing.h) after material upkeep and before movement.

## What counts as passage

The fixture replaces the height field with a straight north–south channel. On the native ten-unit grid, columns within 20 units of the centre are one height unit below the waterline. The other columns are five units above it. Native interpolation determines the two shorelines.

A dry position belongs to the west or east bank if the horizontal line from there to that edge of the map stays strictly above water and the line to the other edge does not. Check every intervening grid column at the same latitude. Along a horizontal line the terrain is linear between columns. A traveller also needs at least 0.74 dry body area to start or finish on a bank. This test is specific to the straight channel.

Entry is the first sample with the centre in water after starting on a bank. The first subsequent qualifying bank determines the outcome. A return to the origin is a retreat. A different bank means physical passage even if the entire journey was possible without reeds. A path staying on shore has no entry.

For supported passage the traveller must also be a guest, have positive relief on every wet sample, and load the same continuous pair of reeds with outer tips on opposite banks. One trip counts once. A missing connection, a gap in use, or a different piece instance interrupts the evidence. Compare elapsed simulation ticks and energy spent with the same start and controls without relief. This test cannot show a choice of route or a benefit in a free sea.

## What each step can recover

1. Use the rule 100 body with neutral limb allocation, the actual held shaft, growth, ground fraction and local grades. Use the existing [balance model](../../LumenCore/Core/shore_load.h) to locate both feet of each free pair. Each foot has half its pair's grounded support. The held pair contributes nothing. The rule 101 middle-grip check runs separately.
2. Only a partially grounded body can benefit. Its grounded weight is the dry fraction times `4 × radius² + held half-length × held width`, omitting the reed term when free. This uses the model's square body and half-density reed. Split this weight over all free feet in proportion to grounded support. A missed foot supplies no load to any reed.
3. Each foot takes the nearest eligible finite shaft within half its width, breaking ties by lower slot. Both reeds must be unheld with positive wetness and remaining life. A reciprocal link must also touch at the sum of the half-widths. A slack link can still shade. Joint strength is the lesser of the two values of `wetness × (1 − wear)`. Use the strongest joint on the selected reed, breaking ties by lower neighbour slot.
4. Sum demand per reed in ascending traveller ID order. Pressure is demand divided by the plan area `2 × half-length × width`. Divide joint strength by the larger of one and pressure. Multiply each contacting foot's support by that adjusted strength, sum over feet and multiply by one minus balance slip. Divide this grip by total contacting support and subtract from one for the reported slip.
5. Relief is half the grip, capped at 0.5. Restore only that fraction of the edge loss in [locomotion](../../LumenCore/Core/tides.h). For native speed after ordinary drag and edge penalty `p = 0.57 × 4 × dry × (1 − dry) × shoreBlend`, add `speed × p × relief / (1 − p)`. Do not apply the balance model's propulsion multiplier. Grip and carrying costs are already in the energy debit.
6. Return one wear debit per loaded reed, `0.000018 × pressure` limited to remaining life. A unit of pressure uses the zero-strain haul rate. The half-loss cap, strength, capacity and wear scales are experimental choices. Disabling support retains the contact calculation, with zero relief and zero use wear.

The query consumes a frozen snapshot. Its one-based contacts refer only to that snapshot. The caller owns the arrays and discards them on failure. No part of this test changes checkpoints, saves, random draws or the existing shade calculation.

## How the comparisons work

[The courses](Passage.inc) use the native turn, locomotion, drag, velocity, energy and haul calculations for a single body on fixed controls. With relief disabled, the final context must match an independent run through native `move` byte for byte. All grips start before travel. New pickups, feeding, collisions, drift and decisions are outside these courses.

- **Matched shade.** The two rows of reeds are 11 units apart. In the intact arm, each row joins across the channel. The disconnected arm swaps partners on each bank. Each new joint has one unit of slack. The checks compare the position, angle, dimensions, wetness, wear and link count of every shading reed on every common tick. Different positions along the route can still expose a traveller to different shade.
- **Wear.** The matched runs record the use debit without applying it. Separate runs charge it after ordinary movement cost and before the native haul and break checks. Account for passive decay independently. The last debit can exhaust a reed. A fresh trip after a native break and rebind must reproduce the intact trip.
- **Interruption.** A native unlink during a fixed turn changes the link count, so it also changes shade. Run each geometry with support on and off. Compare the lateral positions where the paths cross the same eastward transect. A traveller can finish the swim after losing support.
- **Open water.** Two- and three-pair bodies, free and carrying, pass the joint over a submerged bed. Compare the entire final context after 32 movement ticks with native controls. This checks immediate swimming costs and movement. Population survival, route choice and natural crossing frequency remain unmeasured.

[The contact checks](Crossings.c) include a simultaneous load test with one carrier. It samples a frozen set of footprints in both slot orders. It does not model crowd movement or a queue.

## Reading a traveller in a clip

[CrossingBanks.h](../../Source/Lumenlife/CrossingBanks.h) uses the entire 181 × 118 height field, copied at the departure waterline. Build one map with `crossing_banks` for both paths. Bank IDs are one plus the lowest row-major vertex index in each connected component strictly above water. Join dry neighbours along grid edges. For diagonally opposite dry corners in one bilinear cell, their heights above water must have a greater product than the two remaining signed heights. An exact saddle tie is wet. A dry point reaches a dry vertex by following the higher interpolated row, then the higher corner of that row. A distant connection around a bay puts both shores on the same bank.

Use one zero-initialised `CrossingTrack` per path. Feed `crossing_sample` the preceding completed point and up to 128 consecutive completed points for the same era, serial and birth. The caller keeps the seed, rules and replay identity fixed. Use native XY, radius and heading. Rebuild through the displayed tick on rewind. Missing points or changed identities invalidate the result.

The last firm point before a wet centre is the departure. Firm requires a dry centre and at least 0.74 dry area on the frozen map. Entry requires a wet centre. The first firm point after entry determines the exit. A same-bank exit within the departure diameter is a return. A farther same-bank exit stays distinct. An unfinished clip remains pending. An exit after 96 ticks can describe the clip, but falls outside the 96-sample field comparison when that limit has elapsed. These labels establish geography only. Support, costs and shade require separate movement receipts.

## Verify one archive case

Use a source checkout containing [Traveller.c](Traveller.c), the bank header, [LumenCore.c](../../LumenCore/LumenCore.c), the native [footing records](../../Source/ThirdParty/Lumen/LumeFooting.h) and the movement implementation from the same revision. PowerShell 7 builds a single C11 translation unit with MSVC and strict floating point. No editor, game binary or saved world is needed.

Pass the eleven decimal integers of one `FCase` row to `-Case`. In a checkout with the game archive, the following command takes its first case. You can also pass a row directly without the include file.

```powershell
$row = Get-Content ./Source/Lumenlife/CrossingSites.inl |
    Where-Object { $_ -match '^\s*\{' } | Select-Object -First 1
$key = [long[]]([regex]::Matches($row, '-?\d+').Value)
./Tests/Crossings/Run.ps1 -Case $key
```

The fields in order are seed, rule, traveller serial, birth tick, first completed tick, comparison event, last completed tick, shaft slot, touching peer slot, world checksum and tide checksum. The archive uses era one. The event is the first contact in the displayed movements. For a clip with no contacts, use the first movement and zero for both slots. The comparison runs from the event through the last tick. It omits only the focal relief and share of use wear, retaining that traveller's contribution to everyone else's pressure.

Both checksums come from the observed path **after the event tick**. `ll_hash` hashes the native `World` bytes and `ll_tide_hash` hashes the separate `Tide` bytes. Neither is a hash of the image, CSV or comparison arm. Rule, era, serial and birth are checked separately. The observed context must agree byte for byte with an uninstrumented copy at the event and at the end. The checks also require identical incoming position, energy, base speed, feet and shared pressure at the event. The ordered contact pair must remain stationary through its completed sample. Discard partial output if verification fails.

The text record reports the event pose, foot positions, load, reed identities, bank positions and both journeys. The CSV has one row per movement per path. Arm zero is observed and arm one omits support. `held` is the incoming grip, `chargedPiece` is the grip at movement cost and `holdingAfter` is the completed grip. Grip and carrying costs are already included in `cost`. `shade` is actual saving, with −1 for unknown. `assist` is the separate incremental placement credit. A receipt requires positive relief and a higher speed target. `users` is the largest simultaneous body count on any shaft under this traveller's feet. The foreground check measures native separation only. It cannot verify a rendered view.

## Find candidate clips

`./Tests/Crossings/Run.ps1 -Find 709` reads rule 104 through tick 28,800 and writes `Find-104-709.csv`. The available seas are 709 and 71001–71004. Use `-Rules 10401` for the separate flow comparison. To inspect one result, pass `-At` five integers from its row in the order `seed,id,birth,pre,event`, using the same rules. This reconstructs both paths and emits the eleven-value key for verification.

The finder keeps complete, constant-waterline windows of 128 movements around a departure, a contact change, a carry or an uncovered gap in shade. A gap needs measured shade on both sides and no saving or speed recovery in between. A missing measurement interrupts the sequence. Windows can overlap, skip deaths and miss short lives. They supply examples only. Use the field protocol for incidence or evidence of benefit to guests.
