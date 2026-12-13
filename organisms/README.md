# Studying Lumes in close-up

The exterior takes its light from the sky, the inner chambers pulse with body time, and a separate blue or violet glow follows the signed light signal that other Lumes sense. The colour only identifies a signal band. It says nothing about what the sender intended.

The camera and the light do not enter the simulation. Both views derive the pose from traits, tick, locomotion, energy, visible surroundings and the recorded path. A private seed supplies the shared microrelief map. Replaying a shot needs no separate draw state.

## Rendering decisions

- [MBARI’s comb jelly observations](https://www.mbari.org/news/biodiversity-and-biooptics-2020-expedition-log-1/) informed the moving rows of prismatic plates. Lumes are fictional. The plate shimmer and their emitted signals are distinct effects.
- The 3D bell combines a wet outer coat, attenuated light through a thickness proxy, and a bent ray intersecting an ellipsoidal chamber. [NVIDIA’s discussion of real-time subsurface scattering](https://developer.nvidia.com/gpugems/gpugems/part-iii-materials/chapter-16-real-time-approximations-subsurface-scattering) informed the soft terminator. No full volume transport is solved.
- Thin-film intensity varies with the angle and the local film thickness, using three representative wavelengths in a single-bounce approximation. [Khronos materials overview](https://www.khronos.org/gltf/pbr) and [Nakamoto and Koike, 2024](https://www.jstage.jst.go.jp/article/mta/12/1/12_54/_article/-char/en) describe the role of film and base properties. Here the thickness is procedural.
- [Kneiphof and Klein, 2025](https://arxiv.org/abs/2507.02674) discuss filtering illumination for glints. The game uses a much smaller approximation, filtering a tiled slope field with mipmaps before applying the wet highlight. The sun and an analytic sky supply the lighting. The texture occupies about 192 KiB including mipmaps. Distant bodies skip the microrelief and inner folds. The software tier also skips the detailed fin and limb texture samples.
- [Epic’s eye shading notes](https://dev.epicgames.com/documentation/en-us/unreal-engine/digital-humans?application_version=4.27) informed the separation of pupil, iris, corneal reflection and eyelid. A small vertex displacement gives the membrane curvature. Gaze remains a visual cue linked to steering and nearby movement.
- Limb rings use front faces to avoid double shading through a translucent joint. The front feet can reach the surface together while the feet behind them unfold in sequence. Each contact pad spreads three lobes under load and samples several points on the rendered land surface. A sharp turn can still shift a foot, and steep terrain can partly occlude it.
- The 2D microscope pass adds a directional wash, folded highlights, deeper interior colour and a moving nucleus. The larger portraits also show structured vanes and signal colour.

## Verification

Use Node, Playwright and Chrome. Set CHROME_BIN if Chrome is in a different location. Run from the source root.

```powershell
node build.js organisms
node organisms/poses.cjs
node organisms/poses.cjs --software
```

Each run draws nine frames of the actual crossing in seed 306, then inspects the geometry of one tracked creature at 30 samples per second over the deployment and walk. It checks finite vertex attributes, index bounds, reported support height and the live world checksum. Eight samples per world are revisited out of order. Every limb vertex and the contact record must reproduce exactly. The JSON reports include per-world movement of the support point as a fraction of body radius per sample while the same leg bears the load.

| Tier | Worlds | Poses | Exact rewind matches | Missing support samples after first contact | CPU p95 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Hardware | 11 | 5,225 | 88 | 0 | 0.2 ms |
| Software | 3 | 1,425 | 24 | 0 | 0.2 ms |

The CPU timings measure one tracked actor’s pose and geometry update in headless Chrome on the development machine. They exclude GPU draws, the world simulation, other actors and the rest of the frame. The maximum measured shift for consecutive samples on the same support leg was 0.01455 body radii. These findings are local to the tested seeds and build.

In the visual comparison, each pair used identical 3.0 world state, lighting, camera and simulation time, varying only the two organism renderers. Both versions gave the same world checksum after painting six portraits. We inspected four-, six- and eight-legged Lumes, refined the first rear pad that appeared truncated on the steep ridge in seed 306, then corrected a one-sample gap between the two front feet in seed 1524.
