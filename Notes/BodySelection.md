# What does a stronger grip cost?

In a controlled test, a two-pair adult could bring its front pair to a shaft one body radius away only when it had extra capacity at the front. Loading that same pair left less capacity for propulsion. With a heavy reed on level ground, the speed multiplier fell from 0.219 under equal allocation to 0.079 with the front bias.

That comparison asks two separate questions. Can the pair reach the shaft? What happens if we put the same load on that pair? The load test includes bodies that missed the pickup. It does not describe a sequence of decisions in a living sea.

## An opportunity the original test missed

The [geometry fixture](../Tests/BodySelection/Geometry.c) held body size, power, grip controls and shaft placement fixed within each comparison. Allocation ranged from −1 at the rear to +1 at the front. We tested every pair of a two-, three- or four-pair body at birth and maturity, facing both ways on a slope, on level ground, at the waterline and in open water. Each case had a lateral mirror and three load conditions. These 540 sets reuse bodies and scenes. They are not 540 independent populations.

The original pickup probe put the horizontal reed one body radius to the side of the neutral pair’s target. **Neutral allocation missed in all 540 cases.** Both extremes could improve on that result. Neither could do worse. The probe alone could not reveal what extra reach cost elsewhere.

We kept this failure and repeated the geometry at four additional distances. The table compares **each** extreme with neutral. The two extremes give equal totals because the fixture covers front and rear pairs symmetrically.

| Shaft distance in body radii | Additional reachable cases | Previously reachable cases lost | Ties |
| ---: | ---: | ---: | ---: |
| 0.50 | 0 | 0 | 540 |
| 0.75 | 0 | 180 | 360 |
| 1.00, original | 180 | 0 | 360 |
| 1.25 | 0 | 0 | 540 |
| 1.50 | 0 | 0 | 540 |

For the separate load check, the reed centre sat half a radius to the side, with its centre gripped. The light reed had half-length 14 and width 6. The heavy reed had half-length 27 and width 10. There were no links. The dry fraction was 0 in water, 0.5 at the edge and 1 on land. The uphill and downhill grades were +0.6 and −0.6 with a mirrored cross-slope of magnitude 0.25.

Either extreme raised propulsion relative to neutral in 126 cases, lowered it in 194 and tied in 220. The multiplier already includes material drag. It measures one component of motion. There was no energy or reproduction outcome in this fixture. Reversing the fore-aft axis, grip, bias, load and grade together preserved propulsion and reversed the sign of the tilt. Changing grade under full buoyancy left propulsion unchanged. Removing the load restored the free pose.

[All fixed comparisons](Data/10.1/Fixtures/Contrasts.csv) · [Distance sensitivity](Data/10.1/Fixtures/Distances.csv)

## What passes to the next generation?

The [short admission check](../Tests/BodySelection/Legacy.c) recorded the first three-generation chain in Sea 71001 under rule 101. It used the birth API while the new movement rules were still inactive. The founding animal entered the record already 156 ticks old. All three animals had four limb pairs, and we observed each one unladen in deep water at its own first tick of maturity.

| Lume | Parent | Entry tick | Mature tick | Inherited bias | Change from parent |
| --- | --- | ---: | ---: | ---: | ---: |
| #28 | Founder | 0 | 318 | −0.1930 | — |
| #32 | #28 | 401 | 873 | −0.2956 | −0.1026 |
| #39 | #32 | 1,093 | 1,581 | −0.2291 | +0.0664 |

An [independent calculation](../Tests/BodySelection/Pedigree.cjs) reproduced each founder draw and all 12 child mutations in both the marker and inherited arms through tick 1,920. The fixed and marker controls had different body hashes but identical physical records on every tick. There was no disagreement between the recorded bias and the parent value plus the signed mutation, reflected at the bounds. No child in this short sample needed reflection. Separate arithmetic fixtures exercise both bounds.

The same reader followed the two older rules for ten minutes. Ordinary wild had 46 births and Working Shore V1 had 55. Only 23 and 24 parent–child pairs respectively could be compared at the same developmental stage, with equal pair count, in the same terrain band and free of a load. Of 30 original lines, one and two remained. The birth ledger keeps the lost lines.

[Three observed lives](Data/10.1/Fixtures/Family.csv) · [Admission counts and coverage](Data/10.1/Fixtures/Legacy.csv)

## Limits and reproduction

These tests establish transmission and opposing mechanical effects in controlled conditions. They cannot show whether the allocation improves population outcomes. Even a neutral marker can become common when a family has more children. In a synthetic example the offspring-weighted shift was +0.5 under both assignments, giving a difference of zero. The [five-arm protocol](Data/10.1/Protocol.md) fixes the separate comparisons, observation windows and stopping rules for a field study.

Run `./Tests/BodySelection/Run.ps1 -Verify` from the repository root with the [native tools](Build.md). The runner checks the four fixture tables, validates legacy hashes and recomputes the [10.0 field](WorkingShore.md) and [meal comparison](ReedOutcomes.md) summaries from their archives. Use `-Offline` alone for the synthetic and archive checks. Neither command runs the five-arm field study.
