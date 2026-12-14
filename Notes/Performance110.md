# What a growing hand costs

The Windows experiment is optional. On this machine the original four modes stayed within the frame-time limit. In one of the two measured seas the new mode kept many more animals alive and took longer to draw. A separate busy-sea run sustained 10× play.

## Four old modes

The [32 like-rule launches](Data/11.0/Performance/Legacy/Summary.csv) compare 10.6 with 11.0 in pairs, reversing the order in round two. The eight changes in 95th-percentile frame time ranged from −2.53% to +1.69%. All met the 10% threshold. All final states matched. The [schedule](../Tests/Performance102/README.md) covers ordinary, Second Nature, Working Shore and the Body study.

## Working Shore and Endless Forms

Both runs used the same 11.0 Shipping executable. Each cell has four alternating pairs, 90 warm frames and 720 measured intervals per launch at 1920 × 1080 with audio off. The [first comparison](Data/11.0/Performance/Growth/Summary.csv) and [complete repeat](Data/11.0/Performance/Repeat/Summary.csv) each retained 64 launches. Positive values mean longer frame times in Endless Forms.

| Sea | Speed | Working Shore population | Forms population | Paired p95 change | Repeat |
| --- | ---: | ---: | ---: | ---: | ---: |
| 91932 | ¼× | 3 | 59–61 | +90.47% | +90.18% |
| 91932 | 1× | 3 | 59–63 | +78.60% | +79.52% |
| 91932 | 3× | 3–4 | 59–64 | +74.42% | +73.62% |
| 91932 | 10× | 3–7 | 38–66 | +63.64% | +66.90% |
| 91638 | ¼× | 53 | 58–60 | −37.68% | −38.42% |
| 91638 | 1× | 50–53 | 57–60 | −38.12% | −38.08% |
| 91638 | 3× | 48–53 | 51–59 | −15.70% | −15.71% |
| 91638 | 10× | 41–53 | 48–59 | −2.88% | −2.57% |

All four 91932 comparisons exceeded the threshold twice. The word “Quiet” in the tables describes the original workload. The growth sea diverged before the 9,600-tick start. Camera, activity and population can all differ. These measurements cannot isolate the cost of an individual hand. Keep the misses visible even though every launch reached its expected state.

## Same poses and native history

The [native comparisons](Data/11.0/Performance/Native/Windows.csv) ran eight reversed rounds of 2,160 ticks after warming. In 91932 the active arm accumulated 121,323 body-ticks against 9,123 on Working Shore. In 91638 those counts were 117,320 and 100,080. The [matched pose checks](Data/11.0/Performance/Native/Poses.csv) held the inputs fixed, with and without the load. Switching from rule 100 to active growth on those inputs added 12.5–13.9% to the median paired step cost. No matched pose median exceeded 20%.

One extra cost is visible even on identical trajectories. In 91932 with the growth instruction fixed at zero, the median paired change for recording history was +43.48%. The two arm medians were 8.591 and 12.296 microseconds per tick. The raw batched comparison was −1.49%. The history path calls the native step once per tick, so it repeats the extra state and geometry validation on every call. A raw batch pays that entry cost once. In 91638 the corresponding history change was +12.00%. These observations include all work on the path and do not isolate a single function.

The additional native block is 4,104 bytes per world. A full 32-stamp rewind payload is 92,513,408 bytes. Rule 110 also records 16 bytes of instructions per lifetime alongside the 112-byte family row. The [two-hour readback](Data/11.0/Performance/Native/Live-709-110-116080.csv) continued through tick 116,080 with 1,744 admissions and 1,703 deaths. This is the tested restore horizon.

## Real elapsed time

The [live diagnostic](Data/11.0/Performance/Growth/LiveSummary.csv) used a separate executable with the same cook, the normal clock, 10× speed, decision counters and automatic saves. Ten windows of at least 30 seconds and one of at least five minutes finished within one tick of 160 ticks per elapsed second. The longest advanced 49,290 ticks over 308.066 seconds in Sea 91638. It recorded 12 clamped frames, 12 recoveries, 23 intervals over 33.333 ms and two autosaves. The independent reader agreed on 384,549 decisions. Keeping up overall does not rule out visible stalls.

## Check the evidence

The campaign used one Ryzen 7 7735HS and RTX 4070 Laptop GPU on mains. The Shipping build came from `7831cf7`. The delivery harness was integrated at `af34f14` with identical game inputs. The native reader used `1a8a23d` with the same native sources. The [native runner](../Tests/BlueprintPerformance/README.md) and [delivery runner](../Tests/FormsDelivery/README.md) describe the controls. The delivery report signals the four slow comparisons with a nonzero exit. The independent archive checks below require those observations to be retained.

```powershell
node Tests/BlueprintPerformance/Check.cjs Notes/Data/11.0/Performance/Native Native
node Tests/FormsDelivery/Archive.cjs
./Tests/BlueprintReplay/Run.ps1 -Phase Long
```
