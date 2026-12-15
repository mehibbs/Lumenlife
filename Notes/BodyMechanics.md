# The Weight of a Reed

In Working Shore rule 101, **a pair holding a reed cannot also push against the bank or paddle**. Follow two carries in Sea 709. Pippa has two pairs. When her front pair grips, the rear pair takes the load. Gale has three pairs. The middle pair grips while the other two remain available.

| Lume | Free at tick | Holding at tick | Reed | Gripping pair | Pairs with support | Trunk tilt | Slip | Released at tick |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Pippa #52 | 3,987 | 3,992 | 104 | 1 of 2 | 1 | +1.120 rad | 0.701 | 3,997 |
| Gale #51 | 4,111 | 4,116 | 18 | 2 of 3 | 2 | 0 | 0 | 4,154 |

These are two observations from one sea. A positive tilt raises the front. Slip estimates the fraction of available propulsion lost to imbalance. The displayed pose comes from the end of the tick, after the animal and reed have moved. The speed calculation used the earlier pose.

## What changes in a family?

Each Lume inherits reach, power and a bias in how it divides a fixed amount of limb capacity among two to four pairs. A positive bias gives more to the front and less to the rear. A negative bias reverses that trade-off. The animal grows, extending its grasp and developing strength. Gripping changes its support immediately, and release frees the pair again. A raised trunk during a carry alone tells us nothing about inherited posture.

The [hand controller](../LumenCore/Core/palm.h) still supplies one grip pressure. At pickup, the closest reachable shaft wins. An exact tie uses reed slot, then pair number. The selected pair stays bound until release. With more capacity in the gripping pair a Lume can reach farther, but it has less available to move.

In a controlled two-pair comparison, the two bias extremes reached different reeds. On one shared front grip the forward-biased body kept 12.1% of its incoming speed target and the rear-biased body kept 57.9%. When the middle pair of a three-pair body held the reed in open water, both extremes kept 59.3%.

## Limits of the model

The [balance calculation](../LumenCore/Core/shore_load.h) estimates a support area from foot positions, slope, ground contact and buoyancy. A single pair can balance if the combined weight falls over its feet after stepping and tilting. Ground contact is sampled across the body. The model does not test the terrain beneath each toe, simulate falls or learn independent limb movements. Tilt is limited to about 64.2° on land. Pippa reached that limit. The model cannot establish that upright walking, a particular body shape or intentional tool use evolved.

Run `./Tests/Body101/Run.ps1` from the repository root with the [native build tools](Build.md#build-on-windows). The [fixture notes](../Tests/Body101/Load.md) explain the matched family, controls and units. The [production checks](../Tests/Body101/Hooks.inc) compare the native observations with the model and replay each carry from a checkpoint. A separate controlled birth exercise supplies the reed, grip and breeding opportunity. Ordinary wild and the original Working Shore rule 100 retain their earlier mechanics.
