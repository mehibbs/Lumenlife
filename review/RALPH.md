# Lumenlife · Repeatable review loop

Use the build in this folder's parent. The CLI captures evidence and fails on rendering errors or changed simulation hashes. An agent or developer reviews the captures, edits the source and chooses whether to keep each iteration. No external model or service runs in this script.

Run Node 20+ with Playwright available and Chrome installed. Set CHROME_BIN to your Chrome executable on non-default installations. The tests use a temporary browser profile, mute the speakers and build a separate page for each pass. Work from the source root.

## Graphics first

1. Capture the baseline via `node review/loop.cjs graphics g0`. Use a fresh tag each time.
2. Open `review/runs/graphics/g0`. Inspect all eight PNGs at full size. Check shape separation, atmospheric depth, water against the horizon, broken reflections, the shore edge, the toes, visible eye and readable title. Compare silhouettes and food at 1× with the close view. Also check the night scene. Expect variation across GPUs.
3. Pick the largest visible defect. Change the shader, drawing code or camera. Capture `node review/loop.cjs graphics g1` under the next unused tag. Compare the same images with the previous accepted run. Read result.json. Discard regressions or repair them and repeat.
4. Stop when the reviewer accepts the art, the console and WebGL checks are clean, the scene checksums agree and no image is blank or severely clipped. An image statistic alone cannot establish visual quality.

## Performance next

1. Use `node review/loop.cjs performance p0` on hardware, then `node review/loop.cjs software s0` to check the lower-detail renderer. Run them serially. Inspect the renderer name and verify the latter actually uses a software device.
2. Compare the slowest 95th-percentile submissions and callback intervals. They measure different things. The benchmark draws once per callback, while the live application deliberately limits painting. The benchmark Hz column measures browser callbacks, not a user's displayed frame rate. Time to first shore draw includes the prepared renderer and a forward simulation of the sample. Time spent preparing the page is separate.
3. Change one bottleneck and repeat with the next tags. Check `node build.js` followed by `node review/latency.cjs --full` for startup hitches and the delay from choosing the sample to the start of the film. A cold shader cache and different GPUs can cause large timing differences.
4. Repeat a graphics pass under a new tag after changes. Keep the pass only if the scene remains legible and the simulation hashes and save tests match. In this review the reference goals for a warm hardware run were under 10 ms for p95 CPU draw submission and under 400 ms to start an already prepared 3D camera. For the software fallback the goal was at least 14 callbacks/s on the reference system in the tested 3D scenes. These are local review targets.
5. Stop after the quality and timing goals are met on two repeated hardware runs, or after six iterations if further changes have low value. Record remaining limitations before starting another round. Review the opening and sound separately with the full run, then repeat the save and native host checks from README.md.

## Findings from this release

G0 established the scenes. G1 exposed a GLSL reserved word through the compiler check. G2 corrected that error and refined the shared sea and sky fog, wet sand and wakes. G3 changed the camera timing to end on the verified crossing. G4 and G5 improved the framing and moved intervening leaves out of the line of sight.

P0 recorded a 2.28 s wait for the 3D scene. P1 matched colour spaces and compiled shaders early. P2 simplified distant shading on software devices. P3 moved texture synthesis into a local worker. P4 overlapped setup with initial loading and prepared the optional demonstration while its button was visible. P5 repeated the hardware measurement. The first landing draw in P4 and P5 took 125 and 124 ms. The software renderer's close-up callback rate rose from about 11 to about 18/s. The separate, end-to-end first-visit check includes more work. The operating system, graphics driver and final cut of the opening can all affect it.

Archived results are in `review/results`. The failed G1 report is retained to document the regression and recovery. The later main title, sound and first-visit art pass has separate playback checks.

## Desktop review, version 2.1

Step1 put the toes on the visible triangles and added water shed from the recorded path. Step2 combined the gait with the camera scout and prepared the first Canvas 2D effects behind the loading screen. Step3 refined the planet, shore, wet sand and reflections. Step4 included facial motion, garden detail and softer feet. Step5 checked the integrated version with optional voices. The simulation hashes remained identical.

Full1 and Full2 check renderer timing at 1440 × 900. Software Full1 checks the lower detail path. On the RTX 4070 Laptop GPU a separate real-time test using desktop detail in a headless Chromium window submitted about 55 3D frames per second at both 2560 × 1440 and 3840 × 2160. This measures submission frequency on one computer. Display, driver and desktop host can affect playback. The Windows smoke test additionally runs the embedded WebView2 renderer through six moments of the crossing, checks the loaded foot and verifies the final handover and state.

Preparing the GPU paint paths in advance added about 1.35 seconds to one cold start. The longest callback gap during that opening fell from 229 ms to 53 ms. The welcome dialog can still cause a brief pause. Watch the plants in front of the subject and the trailing feet on exceptionally steep banks. The camera can still lose sight of an individual toe there.

## Shore study B

The approved study keeps the swimming bell and gives its walking form a lower centre of mass. A foot makes contact as three small pads. Folded membranes trail the shoulder as the first legs extend. The pupil and leading lobe turn with the underlying steering and nearby motion. No gesture makes a decision for a creature. Tests sampled 5,225 poses over eleven worlds including all three leg counts. Sharp turns right on the world boundary can still produce brief foot slip.

The director of [Piper discussed the intimacy of a shorebird’s perspective](https://www.awn.com/animationworld/captivating-magic-pixar-s-newest-short-piper). [Audubon described his use of real avian gestures](https://www.audubon.org/magazine/behind-scenes-look-pixars-new-short-film-piper). The use of a few moving optical features drew on [Andrew Stanton’s account of designing expressive eyes](https://freshairarchive.org/segments/animator-director-and-writer-andrew-stanton). The rendering, anatomy and recorded motion here are specific to the Lumes.

## Visual references

The rendering code is procedural. The following reading informed the visual experiments.

- [Nikon on dark-field microscopy](https://www.microscopyu.com/techniques/stereomicroscopy/darkfield-illumination) informed the contrast between membranes and internal structures.
- [MBARI's comb jelly observations](https://www.mbari.org/news/biodiversity-and-biooptics-2020-expedition-log-1/) inspired moving colour along the fins.
- [NVIDIA on water simulation](https://developer.nvidia.com/gpugems/gpugems/part-i-natural-effects/chapter-1-effective-water-simulation-physical-models) informed the division of waves between geometry and fine surface normals.
- [Sébastien Hillaire on atmospheric rendering](https://sebh.github.io/publications/egsr2020.pdf) informed the relationship between distant terrain and atmospheric colour. This lightweight sky uses artistic approximations.
- [NVIDIA on post-process depth of field](https://developer.nvidia.com/gpugems/gpugems3/part-iv-image-effects/chapter-28-practical-post-process-depth-field) informed the near and distant blur passes.
