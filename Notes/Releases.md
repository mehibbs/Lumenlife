# Lumenlife releases

[Back to Lumenlife](../README.md) · [Playing and saving](Guide.md) · [Verification](Build.md)

## Deep Time

**14.3.1** explains what each signal means in [Mind](../Simulate/README.md#inside-a-decision). Hover over a heading, node, menu item or number. The critic now has its own **Forecast** heading, separate from the four action preferences. This desktop patch keeps the 14.3 engine and `DeepTime143` worlds.

**14.3** opens the [Mind viewer](../Simulate/README.md#inside-a-decision) from any living Lume on the map. Inspect all 696 weights, hold a reading without changing speed and follow individual inputs to memory, movement and learning. New worlds use `DeepTime143`. Keep earlier builds for their worlds.

**14.2** starts Quick Start at 1×. Select a Lume on **Your World** to inspect it at the current speed. **Movement** compares walking and swimming over time. **Building** explains connections, shared uses and repairs. This build uses `DeepTime142`. Keep 14.1 for its worlds.

**14.1** brings free flight to [Explore](../Simulate/README.md#fly-around-the-world). Fly with **WASD** and look around with the mouse, even while paused. Use **Q/E** to descend or rise, **Shift** to boost and the wheel to adjust speed. Right-click for the cursor or click the centre dot to inspect a Lume. **Ctrl+S** saves. Keep 14.0 for its worlds. New saves go into `DeepTime141`.

**14.0** introduces one persistent engine for the [desktop and 3D views](../Simulate/README.md). Start with the cinematic or go directly to the dashboard. Each Wild sea has independent saves and a recovery copy. Observe changes, select a Lume and visit it in 3D. The final death ends a run. The desktop save format is specific to this build.

## Lucky Thirteen

The 13.x series keeps the rules, original recordings and save format of [The Long Return](Review129.md). Each game build has a separate save folder. See the [baseline checks](Refactor.md) for the worlds and measurements used to compare builds.

| Git tag | Work |
| --- | --- |
| `v13.0` | Captured the 12.9 reference states, study controls and repeatability measurements. |
| `v13.1` | Protected study probes and introduced pinned C formatting and lint checks. |
| `v13.2` | Separated forecasting, learning and action selection in the native controller. |
| `v13.3` | Separated movement, contact, resources and births within the same ordered tick. |
| `v13.4` | Moved the simulation to LumenCore and audio production to Tools/Audio. |
| `v13.5` | Separated the observer’s recorded links and history queries from presentation. |
| `v13.6` | Updated the study instruments and historical source readers. |
| `v13.7` | Reorganised the guides around playing, reproducing a result and building. |
| `v13.8` | [Compared performance](Review138.md) across simulation, playback, rendering and Explorer. |
| `v13.9` | [Recreate and restore 12.9 saves](../Tests/SaveCompatibility/README.md) and check the integrated release against the original sea. |
| `v13.9.1` | Documentation patch. The [README](../README.md#how-does-it-work) explains the simulation, rendering and reinforcement learning, and restores the [field study totals](../README.md#research). The game remains 13.9 and uses `Worlds139`. |

## Earlier releases

<details>
<summary>From the first WebAssembly sea to The Long Return</summary>

![Lightning over the coast as a Lume walks ashore in The First Shore, version 4.1.](Images/Lumenlife-4.1-First-Storm.png)

*The First Shore · 4.1. Switch the storm off with W and the crossing still happens.*

| Git tag | Release | What you can see |
| --- | --- | --- |
| `v1.0` | The First Tide | A C simulation running in WebAssembly. Watch creatures exchange light signals and leave traces in their environment. |
| `v2.0` | Landfall | The sea recedes. Follow a swimmer onto land and look for the first shore birth. |
| `v3.0` | Landfall | Step through neural decisions and remove groups of sensory inputs to see how a response changes. |
| `v4.0` | The First Tide and Landfall | The simulation moves to a native Windows build with a 3D Unreal Engine world, from orbit to the waterline. |
| `v4.1` | The First Shore | Return to the named crossing and trace nearby births, gifts and lessons through the journal. |
| `v5.0` | Civilisation | Lumes inherit reach and strength, drag materials and leave behind structures that can help another generation. |
| `v6.0` | What Zora kept | Replay a lesson twice, omit the imitation update in one world and compare the paths, meals and descendants that follow. |
| `v7.0` | The Hungry Tide | Watch inherited bodies change, follow predation and scavenging, and replay a wild world's highlights. |
| `v7.1` | The Long Watch | See both sides of a pursuit and compare learning, two-way drains and family histories across generations. |
| `v8.0` | Living Light | Watch a tide-lit bell and a wet shoreline, follow both sides of an exchange, and photograph a life in the wild. |
| `v8.1` | A Sea of Lives | Search the family tree, compare inherited traits and trace living populations through time. |
| `v8.2` | The Sounding Sea | Hear live music, distinct animal encounters and changing water, or choose your own mix. |
| `v8.3` | First Light | Fly from orbit to one living Lume and pause to see the neural decision that shaped its movement. |
| `v8.3.1` | A Lesson | See how Lumes learn from experience and from each other. The release build checks the launcher and its game executable. |
| `v9.0` | Second Nature | Watch Lumes learn from familiar neighbours, gifts, losses and shared meals in a Second Nature sea. |
| `v9.1` | Familiar Faces | Trace real separations, returns, meals and transfers from both animals’ perspectives. |
| `v9.2` | The Way Back | Follow visitors and see gaps in activity at shelters, feeding places and crossings. |
| `v9.3` | A Moment Ahead | Choose a persistent resolution and explore two recorded forecasts for Bela in the research guide. |
| `v9.4` | The Cost of Thought | Compare siblings’ inherited tendencies and the decisions and lessons recorded in their lifetimes. |
| `v9.5` | A Light Between Us | Replay three turns with and without one neighbour’s light. |
| `v9.6` | The First Neighbours | Follow the history of a shelter site through changes of material and visitors. |
| `v9.7` | [Performance review](Performance97.md) | Measurements and tests for the 9.6 game. The Windows build and saved worlds stay at 9.6. |
| `v10.0` | [Within Reach](WorkingShore.md) | Follow a held reed and compare the fate of a single food light with and without a push. |
| `v10.1` | [The Weight of a Reed](BodyMechanics.md) | Inspect birth traits, growth and a change of posture under load. |
| `v10.2` | [A Second Try](Practice.md) | Follow repeated attempts and compare them with practice and teaching controls. |
| `v10.3` | [Where Food Gathers](Guide.md#where-food-gathers) | Follow drifting food after a reed changes hands or comes to rest. |
| `v10.4` | [The Short Crossing](Guide.md#the-short-crossing) | Compare travel, footing, wear and shade across the same channel. |
| `v10.5` | [What Survives](Guide.md#what-survives) | Trace a release at death, a later rejoin and an empty shelter. |
| `v10.6` | [Cities of the Tide](Guide.md#journeys) | Follow a traveller between two locations and see who came back. |
| `v10.7` | [The Long Shore](Review107.md) | Compare four modes, revisit the recorded shore and check a two-hour save. The Windows build stays at 10.6. |
| `v11.0` | [The Living Blueprint](Guide.md#the-living-blueprint) | Watch three generations grip reeds, try a parent's reach and follow an inherited change through a gain and a loss. |
| `v11.1` | [Happy Accidents](Guide.md#happy-accidents) | Trace a projected split and loss through ten births and compare four ways to hold one reed. |
| `v11.2` | [A Taste for Light](Guide.md#a-taste-for-light) | Watch inherited digestion in Two Lights, then compare a grain and a fleck on copies of the same meal. |
| `v12.0` | [A Face in the Shoal](Guide.md#a-face-in-the-shoal) | Roam the bay, recognise a familiar swimmer and revisit the last few seconds. |
| `v12.1` | [When the Hand Opens](Guide.md#when-the-hand-opens) | Follow a frond after release or press 8 to advance a live sea. |
| `v12.2` | [A Ripple in the Light](Guide.md#a-ripple-in-the-light) | Watch movement, light and contact unfold on the water and beneath overlapping leaves. |
| `v12.3` | [A Bend in the Shore](Guide.md#a-bend-in-the-shore) | Mark a place with 6 and press the period key to compare it later. |
| `v12.4` | [Look Closer](Guide.md#look-closer) | Use Look closer to move between a visitor, the frond it used and its family. |
| `v12.5` | [My Field Guide](Guide.md#my-field-guide) | Open the Field Guide with 0 to keep a dated observation, question or photograph. |
| `v12.6` | [A Life in Moments](Guide.md#a-life-in-moments) | Turn a page into a silent sequence of photographs and dated cards, then export a local picture story. |
| `v12.7` | [The Patient Camera](Guide.md#the-patient-camera) | Let the camera watch one subject, take over by moving, or play back a page you kept. |
| `v12.8` | [A Habit of Its Own?](Guide.md#a-habit-of-its-own) | Compare seven recorded turns with controlled copies and see why the learning question remains open. |
| `v12.9` | [The Long Return](Guide.md#the-long-return) | Keep a question from a live sea, revisit the evidence after a long jump and share a picture story. |

</details>
