# One shaft, two contacts

Run `./Tests/TipContact/Run.ps1` with MSVC and the Windows SDK. Each run uses a fresh subdirectory of `Saved/TipContact`. The [contact helper](../../LumenCore/Core/tip_contact.h) operates on copies. It has no clock, random stream or link to the live simulation.

## One pull

1. Supply the post-turn `LLBlueprintBody` to `ll_tip_pose`. For one tip supply its positive key, zero for the absent key and zero spread. For two supply distinct positive keys in attachment order. Spread is signed half-separation from −4 to +4 in eighths of the current body radius. At positive spread the first pad moves along `(-fy, fx)`. The function uses the native heading and [11.0 growth inputs](../../LumenCore/Core/growth.h), so changing reach or growth on a copy also updates the targets.
2. For an enabled, free hand, call `ll_tip_primary` with the native array of `LLFrond` values. A successful query with key zero means no candidate. Centre distance must be at most half-length plus pickup radius. Squared distance to the finite shaft axis must be strictly below squared pickup radius. Closest wins, then earliest grid cell, highest slot in that cell and lowest tip key. An existing hold blocks another pickup.
3. Call `ll_tip_grab` on `pieces[anchor.slot-1]` at the pickup pose. It requires pressure above 0.15 and updates the selected copy. Keep the original anchor and supply that same slot for subsequent calls. Scope these values to one run. Birth, revision, holder, grab tick, offset and tip key protect the hold. A standalone shaft has no slot number of its own.
4. Recompute the pose after body movement. `ll_tip_secondary` projects the other pad anew on the held shaft. Its contact disappears on separation. `ll_tip_solve` does this query internally and returns a single `LLTipStep`. Use `stop = 0` normally, or pass the native death or disabled release reason. Use `step.after` for the next tick while `step.release == LL_SHORE_HELD`. Discard the anchor on release.

The caller supplies current wetness, wear, links and body movement. Native material drag uses shaft size, power and link count. Wetness is preserved during a pull. Weather, wetting, drying, link changes, placement, feeding and world bookkeeping belong to the caller. The returned grip and carry effort describe one debit before possible release. Do not charge it again on a native step.

## Material and force

The two separated pads each receive half the area and the developed pickup radius divided by the square root of two. A silent duplication has two identities sharing one full envelope at their common site. Loss restores the full budget to the surviving key.

Each active separated contact receives half the native spring stiffness. Its force is stiffness times the vector from its axial contact to its pad. Its moment is the cross product of the axial lever and force divided by the squared shaft half-length. Sum both forces and both moments from the incoming pose, then apply native damping, angular speed limit, wall limits and wear once. The primary alone defines strain release and wear. A missed secondary leaves only the primary half active.

| Mode | Comparison on a separated hand |
| --- | --- |
| `LL_TIP_ACTIVE` | Apply each available force at its own axial contact. |
| `LL_TIP_EQUAL` | Apply the same total force vector at the primary alone. This isolates the lever change on equal incoming states. Later divergent states can produce different forces. |
| `LL_TIP_MUTED` | Apply only the primary half spring. |
| `LL_TIP_FULL` | Apply the full spring at the primary, even when the second tip misses. |

`step.secondary` reports geometry before the pull, including in controls. `secondaryShare` tells how much stiffness was applied at that point. A release applies no force and clears ownership, slip and torque.

## Checks and interpretation

- [Contact.c](Contact.c) runs as C11 and C++17 with strict floating point. It checks 729 budget cases, silent duplication, loss, reach gains and misses, tangencies, ties, competition, stale holds, effort and force controls.
- [Motion.inc](Motion.inc) checks reflected turns, 162 stationary and recapture runs of 32 ticks, walls, speed, wear and independent copies. Both constructed 16-tick turns retain the second contact throughout. Regrouping ticks into four uneven frames and interleaving the copies reproduces every step. A separate test moves the second pad out of contact and back.
- [Native.c](Native.c) compares one tip and a coincident pair to the unchanged rule 110 implementation on 2,268 fixed cases each. It also follows #47 in Sea 71038 from pickup of reed 157 at 3,857 through release at 3,894. The held shaft matches byte for byte through 3,893. The release check covers motion, wetness, wear, ownership, effort and release cause. Native placement and link processing remain external. Final native world hash is `713265064`.

In a constructed grip with equal forces on opposite levers, the active turn is zero and the matched primary turn is −0.010599996 radians. Moving the shaft centre under the primary reverses that result. The active turn is +0.010599996 radians and the matched primary turn is zero. Reflection reverses the sign. These are one-tick mechanical examples. The recording tests the one-site baseline. Neither establishes a new capability or a population advantage.
