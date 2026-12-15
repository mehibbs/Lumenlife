# Carrying one reed

Run `./Tests/Body101/Run.ps1` from the repository root with the [native Windows tools](../../Notes/Build.md#build-on-windows). The executable stays in the ignored `Saved/Shore101C` directory. These are controlled measurements with fixed inputs. They cannot establish how often a pose appears or which bodies survive in a free sea.

## What varies

[The load model](../../LumenCore/Core/shore_load.h) takes a front [body map](../../LumenCore/Core/shore_body.h), a bias between −1 and +1 and the native juvenile fraction. Zero applied bias gives equal shares. Each pair’s station runs from +1 at the front to −1 at the back. Its share is (1 + 0.5 × bias × station) divided by pair count. Opposite stations cancel, so the shares sum to one. An extreme allocation gives one end three times the share of the other. No pair can disappear.

Strength uses the native power factor scaled by growth and the share relative to an equally allocated pair. Extension and pickup radius take half the relative allocation change. Span is the distance from one hip to the common target. Body radius already includes growth. A newly born animal also starts with 65% of the adult pickup radius and relative strength. Hip and foot coordinates use body radii. Shaft offsets, targets and pickup distances use native units.

A contact sample measures the shortest gap from each target to the finite reed shaft. Reach requires a gap strictly below that pair’s pickup radius. A reachable shaft takes precedence over an unreachable one, then the smallest gap wins. Exact ties use the lower reed slot and then the lower pair key. Outside pickup range the hand can still sense within 92 units. This is a discrete observation at the hand query, without interpolation between ticks. The caller applies grip pressure and retains the pair until release. Sensor channels 0–7 and grip axis 0 bind together.

## What supports the load

The held pair contributes zero support and zero stroke. The dry fraction divides the remaining capacity between ground and water. Each foot record describes a pair, with forward distance and lateral half-width. Use opposite signs on the two sides and half the pair's support and stroke on each. A nonzero stroke can coexist with support at the water’s edge.

The model estimates a static balance at each observation. A fifth of body mass follows the limb stations. The remaining mass is centred. The reed is a half-density rectangle compared with a square one body diameter wide. Its effective weight scales with the dry fraction. Its centre shifts the combined centre of mass. Separately, the distance from the gripping station to the actual point of purchase increases the drag multiplier on land.

The forward and lateral grades are height change per horizontal unit along the heading and its positive perpendicular. The projected centre shifts downhill. The available feet form a strip, with the narrowest stance width and the outermost sole ends as conservative bounds. A single pair has finite sole length. Feet can step and spread within a shared range. Any remaining longitudinal imbalance pitches the body, with positive tilt raising the front. A residual overhang causes slip. Propulsion already includes the native drag term once. The model adds no energy debit.

The dry fraction is a whole-body estimate. Individual toes do not sample terrain independently. The model cannot demonstrate a fully upright gait, independent limb control or the dynamics of falling. The sine of tilt is limited to ±0.9, about ±64.2° at full ground contact. Release removes the load response on the next pose query. An unloaded slope can still affect balance.

## Read the controls

[Load.c](Load.c) keeps a two-pair adult and shaft fixed while changing the grade, dry fraction, width, offset or developmental stage. It also reverses the longitudinal moment and grade, compares three and four pairs and checks both bias extremes. Speed is a multiplier on the incoming velocity target. It excludes terrain and controller effects already present in that target.

[Family.inc](Family.inc) uses native births in Sea 709, with breeding and age set by the fixture. The parent, child and grandchild face the same three shafts separately at maturity. The fixed arm has no bias, the marker and functional arms share the same birth draws, and only the functional arm applies its bias. A separate depleted founder tests loss of a line and invalidation of its former slot. There is no fitness comparison.

The checkpoint exercise uses the neutral target shared with rule 100. It selects a pair geometrically, uses the original native pickup, spring and release, and applies the new speed multiplier to fixed forward controls for ten ticks. The saved state is an in-memory context. Replay must match both the loaded grip and the complete later context through the next birth. This isolates the mechanics from the learner and from file persistence.

[Hooks.inc](Hooks.inc) also exercises rule 101 through the active engine. A newborn encounters a reed by its rear pair. The native code chooses the pair, carries it across slot compaction and releases it. A separate breeding opportunity tests continuation through a later birth. In the [two observed carries](../../Notes/BodyMechanics.md), the checks compare every projected pair during the sampled carry with the direct model, compare grid searches against a reverse exhaustive scan on copies and replay both releases without observation. The unladen speed multiplier stays at one under the ordinary locomotion rules.
