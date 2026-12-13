# A living shore

## How the light reaches a Lume

The 3D coast shares the simulation's height samples, tide height and clock. The renderer reads the active world or historical replay. It never writes back a reward, position or decision. A fixed weather offset comes from a separate random stream keyed by the world seed. Pause, rewind and replay retain the same sky at the same simulation tick and camera pose.

### Sky

Thirteen steps integrate a thin, curved cloud deck. Each occupied sample probes the density twice towards the sun, so a sunlit rim can survive a much darker interior. The varying distance through the deck gives clouds near the horizon greater depth. A seeded, mip-filtered four-channel noise atlas supplies broad weather patterns and eroded edges. Warm dawn colours, overlap between mountain crests, atmospheric light shafts and two moving auroral bands give the horizon a sense of scale. The planet has a shallow ring shadow, swirling jets and partial occlusion of its distant rings.

Two papers informed the trade-offs. [Guerrilla's Nubis³](https://www.guerrilla-games.com/read/nubis-cubed) describes voxel clouds that can also be explored in flight. Our observation camera stays near the ground, so a thin layer with explicit integration is enough. [Olajos, Doggett and Goswami at HPG 2026](https://fileadmin.cs.lth.se/graphics/research/papers/2026/environmental_volumetric_neural_shading_of_clouds_for_real_time_rendering/) make viewing thickness and changing sky illumination explicit in a learned rendering system. Lumenlife uses analytic approximations for both. The neural networks belong to the Lumes themselves.

### Cast shadows

Terrain shadows use a single world-space sweep based on the direction of the sun. Rebuilding this map when the seed changes lets both rock and water query the same skyline as the tide drops. The [DLR height-field study](https://elib.dlr.de/101497/1/main.pdf) motivated the fixed-azimuth approach. The day cycle changes intensity and colour while the light direction stays fixed.

The 1024 × 1024 local shadow map uses each plant and creature's own vertex shader, geometry and animated uniforms. The window moves in whole light-space texels. Five hardware-filtered depth comparisons soften penumbrae. This is a local application of [percentage-closer filtering](https://developer.nvidia.com/gpugems/gpugems3/part-ii-light-and-shadows/chapter-8-summed-area-variance-shadow-maps). Terrain and water receive the shadows. This pass does not model translucent absorption inside each limb. Up to six nearby Lumes add coloured illumination from the current signal and light state. The local passes fade away on distant shots.

### Shallows

A refracted ray takes two height samples at the actual shelf. Red, green and blue attenuate by different amounts along the ray. The same procedural stone field supplies microrelief on dry and submerged ground. A moving caustic pattern, the breaking wavefront and patches of foam all depend on water depth. Filtered planar reflections include the live sky and visible actors. The water is an optical model and cannot move a Lume.

The [SIGGRAPH presentation on breaking waves](https://advances.realtimerendering.com/s2022/) motivated the use of several overlapping scales at the shore. [NVIDIA's water caustics study](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-2-rendering-water-caustics) informed the choice of a projected caustic approximation. The sea does not run a fluid solver or trace photons.

### Limits

On a software GPU the smaller target omits the volumetric layer, dynamic shadow map, fine pebble field, camera reflection pass and optical postprocessing. The full scene draws at a maximum of 3840 × 2160 when fine reflections are enabled on supported hardware. Local shadow casters are limited to the visible animal and plant batches. Individual shadows can drop away at the edge of the camera view. The camera may see small differences in foam on steep slopes because the terrain and the water surface use different mesh spacing.

## Verification

With Node and Playwright available, build from the source root and run the following commands. To select a particular Chromium executable, set the environment variable `CHROME_BIN`.

```
node build.js
node atmosphere/coast-test.cjs
node atmosphere/coast-test.cjs --uhd
node atmosphere/coast-test.cjs --software
```

The test visits each of three seeds, renders the first natural crossing from several angles, and returns to the first shot. Each draw must leave the live and replay simulation bytes unchanged. The test checks the graphics API error state, highlight clipping, and a repeated 216 × 135 capture on the same device. These are local regression checks. Image hashes need not match between devices.

### Measurements during development

The three seeds 306, 101 and 9874 passed the replay and API checks at 1440 × 900 and 3840 × 2160 on an RTX 4070 Laptop GPU and in the reduced SwiftShader mode. All 45 sampled draws left the world bytes unchanged. Eight repeated captures matched exactly and one differed by a single 8-bit step in one colour channel. A previous test had caught foliage blending into the next frame on a software GPU. Replacing the complete image at each transfer fixed that issue.

In an additional Opal Deep pass on this machine, the four 3D scenes took 1.6–2.1 ms for the 95th percentile CPU submission time at 1440 × 900. The software renderer used a 506 × 316 internal surface and reached 19.5–21.1 animation callbacks per second in the final pass. A busy machine can be substantially slower. These measurements do not predict displayed frame rate on another machine. The 4K test covers image stability and correctness only.

