# Footing through a shallow channel

Run `./Tests/Crossings/Run.ps1` from the repository root with the [Windows native tools](../../Notes/Build.md#build-on-windows). The executable and output stay in `Saved/Shore104I`. These are constructed, fixed-input checks. No game rule calls [the query](../../Bridge/Core/shore_footing.h).

## What counts as passage

The fixture replaces the height field with a straight north–south channel. On the native ten-unit grid, columns within 20 units of the centre are one height unit below the waterline. The other columns are five units above it. Native interpolation determines the two shorelines.

A dry position belongs to the west or east bank if the horizontal line from there to that edge of the map stays strictly above water and the line to the other edge does not. Check every intervening grid column at the same latitude. Along a horizontal line the terrain is linear between columns. A traveller also needs at least 0.74 dry body area to start or finish on a bank. This test is specific to the straight channel.

Entry is the first sample with the centre in water after starting on a bank. The first subsequent qualifying bank determines the outcome. A return to the origin is a retreat. A different bank means physical passage even if the entire journey was possible without reeds. A path staying on shore has no entry.

For supported passage the traveller must also be a guest, have positive relief on every wet sample, and load the same continuous pair of reeds with outer tips on opposite banks. One trip counts once. A missing connection, a gap in use, or a different piece instance interrupts the evidence. Compare elapsed simulation ticks and energy spent with the same start and controls without relief. This test cannot show a choice of route or a benefit in a free sea.

## What each step can recover

1. Use the rule 100 body with neutral limb allocation, the actual held shaft, growth, ground fraction and local grades. Use the existing [balance model](../../Bridge/Core/shore_load.h) to locate both feet of each free pair. Each foot has half its pair's grounded support. The held pair contributes nothing. The rule 101 middle-grip check runs separately.
2. Only a partially grounded body can benefit. Its grounded weight is the dry fraction times `4 × radius² + held half-length × held width`, omitting the reed term when free. This uses the model's square body and half-density reed. Split this weight over all free feet in proportion to grounded support. A missed foot supplies no load to any reed.
3. Each foot takes the nearest eligible finite shaft within half its width, breaking ties by lower slot. Both reeds must be unheld with positive wetness and remaining life. A reciprocal link must also touch at the sum of the half-widths. A slack link can still shade. Joint strength is the lesser of the two values of `wetness × (1 − wear)`. Use the strongest joint on the selected reed, breaking ties by lower neighbour slot.
4. Sum demand per reed in ascending traveller ID order. Pressure is demand divided by the plan area `2 × half-length × width`. Divide joint strength by the larger of one and pressure. Multiply each contacting foot's support by that adjusted strength, sum over feet and multiply by one minus balance slip. Divide this grip by total contacting support and subtract from one for the reported slip.
5. Relief is half the grip, capped at 0.5. Restore only that fraction of the edge loss in [locomotion](../../Bridge/Core/tides.h). For native speed after ordinary drag and edge penalty `p = 0.57 × 4 × dry × (1 − dry) × shoreBlend`, add `speed × p × relief / (1 − p)`. Do not apply the balance model's propulsion multiplier. Grip and carrying costs are already in the energy debit.
6. Return one wear debit per loaded reed, `0.000018 × pressure` limited to remaining life. A unit of pressure uses the zero-strain haul rate. The half-loss cap, strength, capacity and wear scales are experimental choices. Disabling support retains the contact calculation, with zero relief and zero use wear.

The query consumes a frozen snapshot. Its one-based contacts refer only to that snapshot. The caller owns the arrays and discards them on failure. No part of this test changes checkpoints, saves, random draws or the existing shade calculation.

## How the comparisons work

[The courses](Passage.inc) use the native turn, locomotion, drag, velocity, energy and haul calculations for a single body on fixed controls. With relief disabled, the final context must match an independent run through native `move` byte for byte. All grips start before travel. New pickups, feeding, collisions, drift and decisions are outside these courses.

- **Matched shade.** The two rows of reeds are 11 units apart. In the intact arm, each row joins across the channel. The disconnected arm swaps partners on each bank. Each new joint has one unit of slack. The checks compare the position, angle, dimensions, wetness, wear and link count of every shading reed on every common tick. Different positions along the route can still expose a traveller to different shade.
- **Wear.** The matched runs record the use debit without applying it. Separate runs charge it after ordinary movement cost and before the native haul and break checks. Account for passive decay independently. The last debit can exhaust a reed. A fresh trip after a native break and rebind must reproduce the intact trip.
- **Interruption.** A native unlink during a fixed turn changes the link count, so it also changes shade. Run each geometry with support on and off. Compare the lateral positions where the paths cross the same eastward transect. A traveller can finish the swim after losing support.
- **Open water.** Two- and three-pair bodies, free and carrying, pass the joint over a submerged bed. Compare the entire final context after 32 movement ticks with native controls. This checks immediate swimming costs and movement. Population survival, route choice and natural crossing frequency remain unmeasured.

[The contact checks](Crossings.c) include a simultaneous load test with one carrier. It samples a frozen set of footprints in both slot orders. It does not model crowd movement or a queue.
