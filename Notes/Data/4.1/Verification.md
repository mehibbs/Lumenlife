# Verification · Lumenlife 4.1

## What the player can rely on

A hands-off run starts at the opening in Opal Deep, seed 306. It advances through the real world clock and the slow Landfall camera. It runs for 12 simulated minutes before the first observer interaction. A fixed presentation step accelerates this diagnostic. The simulation still performs all 11,520 ticks.

The camera moves from Sorrel to Delta, a former pupil. Landfall brings Hal, Delta’s sibling, into view. The camera then follows Goldie, Hugo and Nora at successive deaths. These transitions arise from the observed relationships. The executable does not carry a list of creatures to follow.

At the end of that run Nora is alive. The journal records 49 living Lumes, the tenth generation, a score of 87 and a peak of 92 at tick 8594. Hal’s Reach has seen 13 births on land, 25 gifts and 49 lessons. The complete world checksum is 2962316894. Other seeds produce different outcomes.

## Test results

- The native observer and the untouched simulation produced identical core state bytes in matched runs. The observer test checks parent, child, pupil, founding family, extinction and reseeding. It also checks the marker for each of the nine firsts and verifies the three score components against the living population.
- After the hands-off run, the Windows diagnostic exercises the actual HUD hit targets and control handlers. It opens the inspector, world journal, family view and help, switches weather, hides the HUD, rewinds, restores live focus and checks the save after rebuilding the same world. It then checks a milestone replay, a rewind before a birth, a rewind before the crossing and all three quality profiles. Testing used offscreen capture and synthetic inputs. It did not exercise a human clicking a physical mouse.
- All weather comes from the presentation. A single flash at 10.55 seconds in the crossing precedes a thunder roll at 11.45 seconds. The 21.6-second preview uses 648 consecutive Unreal renders at 1920 × 1080. It was made at 75% internal resolution during the graphics pass. The final game requests 100% in the film. The preview combines the same score, sea and weather assets at encoding time. The encoded soundtrack measured −25.7 LUFS and −10.3 dB true peak. Speaker playback in Unreal has not been measured.

## Frame timings

Measured on the RTX 4070 Laptop GPU and Ryzen 7 7735HS. Each packaged Windows run uses 1920 × 1080 output, offscreen rendering, sound and vertical sync disabled. Each pass discards 90 warmup frames and records 720 consecutive game thread intervals, including waits for rendering. Driver compilation at startup is outside this test. Laptop power and thermal conditions affect the measurements. The results are single runs.

| Scene | Resolution per axis | Mean fps | Median ms | P95 ms | P99 ms | Worst ms | Over 33.3 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Crowd at 1× | 100% | 58.97 | 16.60 | 25.85 | 32.64 | 38.51 | 4 |
| Crowd at 3× | 87% | 70.06 | 13.78 | 22.08 | 25.36 | 28.25 | 0 |
| Crowd at 10× · Auto | 75% | 74.82 | 12.02 | 21.38 | 24.60 | 83.00 | 2 |
| Crowd at 10× · Full | 100% | 63.48 | 14.25 | 25.27 | 30.91 | 62.18 | 4 |
| The First Tide | 100% | 87.21 | 9.98 | 20.75 | 24.66 | 41.08 | 1 |
| Landfall with storm | 100% | 71.07 | 13.83 | 16.67 | 21.83 | 40.76 | 1 |

The speed comparison starts in the same ten-minute-old world. The 1× and 3× passes cover shorter stretches of simulated time than the 10× passes. To isolate quality changes, use the two 10× rows together. They sample the same 38–50 creatures at the same instants and end at the same tick 11760, hash 3367247873. The selected Lume always has the full mesh. Control text renders at output resolution in every mode.

In these matched 10× runs, the automatic setting increased average throughput by 17.9%. Median frame time fell from 14.25 to 12.02 ms. The automatic run still had one 83 ms frame. This is a trade-off between detail and smoothness. Press P to lock full detail. Pausing restores native resolution and the maximum detail profile automatically.

## Earlier comparisons that guided the settings

Before the speed presets, with 75% internal resolution, the busy scene ran at 52.69 fps drawing every body and 68.09 fps with conservative offscreen culling. All twelve 60-frame groups improved. Two frames in each run were over 33.33 ms, with one 69.69 ms outlier in the faster run. The observer does not alter neural decisions.

In a separate 75% test, the crossing averaged 77.12 fps with rain and 79.69 fps with clear skies. Both ended at tick 3500 with checksum 883618809. This does not predict the cost on other hardware. The archived notes include raw CSV timing samples.

## Limits

The upper population limit of 256 has not been profiled. Occasional hitches and visible repetition in bright water reflections remain. Shore records count nearby events, without establishing that anyone chose a home or a particular lesson survived. Stage III and IV are design proposals. Saves are tested within this internal build only.
