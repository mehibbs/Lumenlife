# Shallow-water fixtures

Run `./Tests/Screens/Run.ps1` using the [native Windows tools](../../Notes/Build.md#build-on-windows). The four C11 programs run serially and write build products under `Saved/Shore103H`. They construct terrain, lights and reed poses in Working Shore rule 100 storage and call [shore_flow.h](../../Bridge/Core/shore_flow.h) directly. A separate check uses the native current-only rule on a constructed scene.

## What moves

[Drift.c](Drift.c) checks that moving singles preserves the rest of the native context byte for byte. The current follows the terrain contour in submerged shallows. A triangular 512-tick cycle reverses direction halfway through. Speed reaches three native units per second at a grade of one. Flat terrain has no current. A move must stay in the same nutrition band, even across a terrain seam. Birth, generation and whole-second expiry stay with the light.

The query reads the current tick after supply and decay, before building the sensing grid. The two grid pointers in `LLReedScene` are unused. A successful query defines only the first `stats.count` records in the caller's batch. This includes obstructed lights that stayed put. Check the run, rules, era and tick, then verify every instance against the frozen pool before applying any XY update. A failed query has zero records. The batch is temporary.

## What stops a light

[Obstruction.c](Obstruction.c) compares the grid with an [exhaustive search](Reference.h) using distance to a finite segment. Each unheld shaft presents a round-ended strip. Its effective radius is the smaller of half width and water depth at the nearest spine point, multiplied by wetness and remaining material fraction. This immersion sample stays fixed over one step. The first contact removes inward motion for the remainder of the step. A second obstruction stops the light. A jam, a boundary veto and a rounding limit have separate flags.

The untouched control excludes grabbed pieces and reeds involved in links. In the full comparison, untouched, linked, handled and placed reeds share the same physics. A placement is an observation of geometry. The record alone cannot identify a deliberate action or establish credit for a meal. A mask disables one identified reed for one identified light while leaving other pairs eligible. A held reed can only sweep after ordinary feeding.

## Reading the gap comparison

[Gap.c](Gap.c) follows the same light past two tips for 96 ticks. It compares an opening, a prescribed placement, still water, current alone, untouched material, and removal of one interaction for either one tick or the whole interval. Passage means reaching x = 679.5. The three-light case counts distinct lights and simultaneous congestion separately from repeated contacts. It also restores a checkpoint mid-obstruction.

Feeding uses fixed mouth positions and the native contact order specified by the fixture. The upstream visitor has room for only 0.25 energy. The downstream visitor can reach a light only if it travels far enough past the gate. The output counts meals, actual absorption, zero-value meals and uneaten study lights. A separate check exercises the native grid, feeding and held sweep in sequence. These examples measure physical displacement and allocation under controlled conditions. They cannot establish how often this happens, what a Lume learned or whether a screen benefits a population.

## Following the same pair

[Attribution.c](Attribution.c) checks a placement followed by another holder's shorter movement. The last recorded release must agree with the current material, grab, pose and era. A guest must be a different individual who absorbs positive energy. The comparison copy may omit one reed for one light from the first contact through the following 95 ticks. Check eligibility before each drift using that copy's previous completed tick. A regrip or meal after drift ends the intervention before the next step. Once stopped, the mask stays off. A later sweep interrupts attribution even when the meal itself can still be observed.

[Trace.h](Trace.h) compares incoming light allocations by native slot, generation, type and original XY. It recovers the supply site before drift, a held sweep or feeding on the arrival tick. The comparison assumes complete observations without nudges.
