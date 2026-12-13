# Verification · Lumenlife 4.0

Tested on Windows with an RTX 4070 Laptop GPU and Ryzen 7 7735HS. The opening and 10× tests ran from the delivered Windows folder. The two crossing tests used the preceding coastal build. Each offscreen pass started via Lumenlife.exe, used a fresh save directory, disabled sound and vertical sync, discarded 90 warmup frames and recorded 720 consecutive frame intervals. Unreal is configured for 75% resolution with temporal super resolution. FPS is frames divided by total elapsed time. The timings exclude loading screens and the initial shader warmup. A laptop’s power setting and temperature can change the results.

| Scene and output | Lumes | Mean FPS | Median ms | P95 ms | P99 ms | Over 33.33 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| The First Tide at 1920 × 1080 | 30–32 | 108.78 | 8.65 | 13.43 | 18.52 | 1 |
| Crossing at 1920 × 1080 | 14–15 | 82.62 | 12.39 | 13.49 | 18.41 | 1 |
| Live 10× at 1920 × 1080 | 38–50 | 64.59 | 13.94 | 24.57 | 28.29 | 2 |
| Crossing at 2560 × 1440 | 14–15 | 79.86 | 12.67 | 14.15 | 18.22 | 2 |

The First Tide test covers the entire 24-second opening. The longest frame took **41.05 ms**. At the handoff it reached tick 277, hash 732466320. A second set of camera checks tracks the parent and offspring through the handoff. Both tests on the delivered build used `-NoSound -RenderOffscreen -NoVSync -LumeBench` with `-LumeBegin` for the opening or `-LumeLive` for the population test.

The crossing rewinds the six seconds leading to the first confirmed landing. The live test starts at ten simulated minutes, advances at ten times simulation speed with a fixed 60 Hz display step and follows one creature with the inspector visible. The 720 measured frames advance two simulated minutes, ending at tick 11760, hash 3367247873. Its longest frame took **66.58 ms**. The samples are game-thread wall time. They include rendering waits and do not isolate GPU costs.

In the coastal build the longest intervals were **44.87 ms** at 1080p and **47.77 ms** at 1440p. The camera now visits a sample of views under the opening title before the soundtrack starts. In the previous build the longest intervals during the crossing were 111.83 and 212.85 ms. The second test had warmer driver caches as well as code changes. An occasional hitch remains. No test reached the engine limit of 256 Lumes.

The proof suite samples selected points in the opening and live play. The final check samples 225.45 seconds and verifies the recorded pioneer and event tick. Under ordinary 1× play the same event occurs after approximately 225.4 seconds on screen, at 03:38.75 world time. The opening advances a running world to tick 277.2 before switching to normal speed.

## Landfall checks

- Seed 306 reached tick 3500 at state hash **883618809** in both versions. The native landing body has six legs, 119 decisions and a radius of 11.80 world units. All 14 walking flags were unchanged on the next tick.
- Under the new rules Hal next returned to swimming at tick 4499, 62.44 seconds later. The older rule returned Hal to swimming after 2.06 seconds. Replaying from tick 3501 to 9600 reproduced the same complete state, hash **1064241453**.
- Native legacy mode matched all 120 reference WebAssembly snapshots byte for byte across eight worlds. The shore rules intentionally change the future following the first landing.
- The offscreen Unreal editor game restored the selected individual and exact state at landing. The 3.0 importer accepted the Windows build’s export at tick 3500 and continued under 3.0 rules through 3980. The footage is a defined camera pass, with the two game audio masters mixed during video encoding.

## Shoreline test population

The gameplay study used a separate tuning group and then compared matched ten-minute runs of seeds 2001–2048. Figures pool completed visits on land. Natural differences between worlds remain large.

| Held-out measure | Prior rules | Current rules |
| --- | ---: | ---: |
| Completed visits | 11,811 | 6,056 |
| Median completed visit | 3.38 s | 6.81 s |
| Shorter than 0.75 s | 17.3% | 1.1% |
| Pioneer returned to water by 5 s | 27 of 48 | 15 of 48 |
| Dry grid at 08:50 | 44.8% | 58.2% |
| Mean births on land | 12.33 | 24.88 |
| Worlds with an extinction | 4 of 48 | 4 of 48 |

The experiment combines several changes, including available habitat and locomotion. It does not establish that brains are smarter or that survival improves. Long-running population density remains a useful test for the next version.
