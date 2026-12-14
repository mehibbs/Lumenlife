# Two Lights on Windows

On the test machine, Two Lights sustained 10× play for five minutes. **Frames were slower in Sea 91638** at every tested speed compared with Endless Forms. Both histories replayed correctly. The four earlier modes we compared across releases stayed within the 10% frame-time threshold.

## What players may notice

In Sea 91638 at normal speed, the 95th-percentile frame time rose from 16.93 to 28.05 ms in the first comparison and from 14.72 to 25.25 ms on repeat. That can make movement look less smooth even when the simulation keeps up.

Each column below gives the median of four paired percentage changes at 1920 × 1080. Positive numbers mean slower frames. The order of the two rules alternated. The percentages use individual pairs, so they can differ from the ratio of the two median frame times.

| Speed | 91638 first | 91638 repeat | 91932 first | 91932 repeat |
| --- | ---: | ---: | ---: | ---: |
| ¼× | +47.07% | +40.22% | +3.95% | +4.66% |
| 1× | +65.89% | +70.82% | +3.33% | −1.05% |
| 3× | +19.07% | +21.92% | +9.02% | +10.78% |
| 10× | +12.75% | +11.41% | −1.55% | −0.76% |

The [paired tests](TasteDelivery.md) used 64 launches per run. An intervening run overlapped a local file search during its early rounds. We excluded it from the table and repeated the full schedule. Each clean run reached all 16 native endpoints.

The seas had already run for 9,600 ticks before warm-up. One changed meal can change the subsequent path of a family. For example, in the 10× comparison on 91638, Endless Forms had 48–59 swimmers and Two Lights had 42–54. Across 2,160 ticks, animals carried reeds for 4,804 and 18,424 body-ticks respectively. A smaller population can still have more work to do. The frame measurements include the different animals, activity and camera views. We have not isolated the reason for the largest differences.

## Same inputs and older rules

The [native controls](TastePerformance.md) reset both copies to the same physical input before each timed step. We sampled steps without a solitary meal, with unchanged offers and with at least one changed offer. Across two seas and two repetition counts, the median paired increases ranged from 5.49% to 14.43% in the first run and 7.07% to 9.43% on repeat. Both runs stayed below the 20% investigation threshold on these matched inputs.

The native simulation context stayed at 2,837,384 bytes. The 32 rewind stamps still used 92,513,408 bytes of payload. The digestion state occupies 11,168 bytes of storage that the separate social rule uses for memory.

We also compared five existing rules across versions in the native simulation. Three comparisons of the slowest tick per window crossed 20% initially. Only Second Nature in 91638 repeated that warning, at +45.1% and +26.3%. The median maxima in the repeat were 277 and 328 microseconds. Its 95th percentile changed by +0.05%. The repeat also flagged the maximum in Working Shore at 91638 and the 99th percentile in Body study at 91932. The cause of these isolated slow ticks remains uncertain.

The separate [same-rule Shipping check](../Tests/Performance102/README.md) paired 11.1 with 11.2 across 32 launches of ordinary wild, Second Nature, Working Shore and Body study. Changes in the paired 95th-percentile frame time ranged from −0.88% to +1.17%.

## Time, decisions and saves

The live diagnostic passed ten 30-second windows and one 300-second window in Sea 91638 at 10×. It reproduced 792,476 decisions in order. The sustained window delivered 48,000 ticks in 300.001 seconds. Both automatic saves matched the native replay. No window exceeded one tick of error or needed a time clamp. The [separate two-hour test](Build.md#a-taste-for-light-verification) restored Sea 71038 and continued through tick 116,080 with all 17,045 solitary contacts intact.

The Windows candidate was built from `3ccbf0ce1f7692c1960e70da96de855d7752b2ed`. Its inner Shipping executable has SHA-256 `67c15cf45f41c7a6324d99aa07d48bc9308358b8eeb5aa05e88e59825bddd973`. The live diagnostic used a separate instrumented executable and the same cooked content. These tests used offscreen rendering and automated controls. Speaker output and physical input devices were not tested.
