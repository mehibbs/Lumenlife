# Timing Within Reach

**The live sea kept up with 10× after a clock fix. Three short stalls still froze the picture.** We measured the Windows build on the same laptop as the [9.7 review](Performance97.md), with MSVC 14.44 and Windows SDK 10.0.26100. These tests cover two original ecologies and the opt-in Working Shore rules. They cannot predict every sea or physical display.

## Where the time went

The first test ran four 30-second windows with the game set to 10×. All decisions and random states matched an independent native replay. Three windows delivered only 153–157 ticks per second. Each had a single frame that took 0.84 to 1.55 seconds. Unreal supplied 0.4 seconds and the game capped that at 0.25 seconds for presentation. The simulation had been using the same cap. [Original results](Data/10.0/Performance/OriginalClock.csv) and [individual stalls](Data/10.0/Performance/Stalls.csv) retain those failures.

In uninterrupted live 10× play the game now uses the elapsed time between frames when the presentation delta reaches its cap and the interval is at most two seconds. It simulates every intervening tick. Pauses, menu returns, replay and longer suspensions retain the existing limit. The picture can still stop during a stall and then jump ahead. The cause of the long frames remains open.

| Sea | Rules | Ticks / wall seconds | Decisions | p95 frame time | Frames over 33 ms |
| --- | --- | ---: | ---: | ---: | ---: |
| 91638 | Ordinary | 4,802 / 30.013 | 40,573 | 19.90 ms | 0 |
| 91638 | Second Nature | 5,007 / 31.296 | 45,565 | 21.14 ms | 2 |
| 91638 | Working Shore | 4,891 / 30.573 | 37,515 | 22.96 ms | 2 |
| 71028 | Working Shore | 5,007 / 31.299 | 35,896 | 22.18 ms | 2 |

Each [repeated window](Data/10.0/Performance/LiveSummary.csv) finished within one tick of 160 times elapsed wall seconds. The checker verifies every frame’s completed tick, random state, decision count and decision order against a native reader. The independent executable also checks the state hashes. We measured an instrumented Shipping build at 1920 × 1080 with 90 warm draws, sound off and 75% internal resolution. The busy sea started at tick 9,600 and Tavi’s sea at 21,438. The latter included 41,704 hauls and 749 light displacements. The test watched for other builds, games and named studies once per second and found no overlaps. A short background job could evade those checks.

## Cost of a tick

The [native comparison](Data/10.0/Performance/Gate.csv) uses eight rounds per scene with reversed order. Each arm replays ticks 9,601 through 11,760 in quiet Sea 91932 and busy Sea 91638. All 12 paired medians stayed below the 20% limit, with and without history. In the busy window, ordinary raw tick time changed by +0.69% compared with the 9.7 code. Second Nature changed by −0.01%. Working Shore ran faster than ordinary there, but it averaged 46.3 animals against 55.3. The different populations rule out attributing that difference to the contact calculation.

The first isolated comparison ran the unmodified haul on a freshly copied context while the solver used the original address. We discarded that cost estimate because the two memory access patterns differed. The [corrected test](Data/10.0/Performance/Held.csv) restores the same inputs at the same address, warms both paths, alternates ABBA and BAAB order and measures empty timer calls. It verifies that only eligible light positions differ. The additional cost per tick with a held piece was **0.447 µs** in the quiet scene and **0.396 µs** in the busy one. These are [warm-input measurements](Data/10.0/Performance/HeldSummary.csv).

## Packaged frame times

All 192 accepted Shipping launches matched their [native endpoints](Data/10.0/Performance/Endpoints.csv). Four pairs overlapped another monitored process and were repeated in full. The [launch table](Data/10.0/Performance/Frames.csv) and [intervals](Data/10.0/Performance/Frames-ms.csv) retain all 200 launches. Among the 138,240 accepted intervals, 24 exceeded 33 ms and 17 exceeded 33.333 ms.

The [paired changes](Data/10.0/Performance/Pairs.csv) use four rounds, reversing the order on alternate rounds. The table gives the median percentage change in p95 frame time. The two historical columns compare 10.0 with the preserved 9.6 runtime under the same rules. The last column compares two different seas inside 10.0, each starting from the same seed.

| Sea | Speed | Ordinary | Second Nature | Working Shore vs ordinary |
| --- | ---: | ---: | ---: | ---: |
| Quiet | ¼× | +0.67 | −0.35 | −0.42 |
| Busy | ¼× | +1.22 | +1.74 | **+33.20** |
| Quiet | 1× | +0.08 | +0.07 | −4.10 |
| Busy | 1× | −1.16 | +2.07 | **+10.42** |
| Quiet | 3× | +0.16 | +0.63 | −9.45 |
| Busy | 3× | −1.15 | −0.02 | +5.96 |
| Quiet | 10× | −1.79 | −1.12 | **+10.26** |
| Busy | 10× | +0.93 | −1.23 | +5.67 |

All 16 same-rule cells stayed within the 10% limit. Three of the eight Working Shore comparisons exceeded it. The busiest slow scene rose from 21.10 to 28.09 ms despite having fewer animals. That difference remains unexplained. Keep the population limits and revisit rendering in the same scene. The [summary](Data/10.0/Performance/Summary.csv) includes population ranges, means, percentiles and tail counts. One of four busy 10× Second Nature candidate runs fell short of 160 ticks per second under fixed steps. The live clock above measures a different workload.

## Save and rewind

Each native context grew by 1,540 bytes, or 49,280 bytes across the 32 rewind copies. The [Shipping probes](Data/10.0/Performance/LiveOperations.csv) measured 92,420,576 bytes of allocated rewind storage at both ten minutes and two hours. Recorded life rows occupy 88 bytes. The caller-owned observation buffer uses 45,104 bytes and stays out of checkpoints.

At tick 115,200 in Sea 709, verified restore took 5.57 seconds ordinary, 5.99 seconds in Second Nature and 5.54 seconds in Working Shore. The first rewind to 115,199 took 8.29, 8.13 and 7.82 ms respectively. All three matched independent checks through 116,080. These are individual readbacks, so differences of a few tenths of a second need repeat measurements.

## Reproduce

Use PowerShell 7 with host-wide process visibility, an idle machine and the [Windows tools](Build.md). Keep the 9.6 reference package in its own folder. The probe build uses a copy of the current cook. Give every new run a fresh tag. The native table checker works without Unreal.

```powershell
node Tests/Performance100/NativeCheck.cjs --archive
node Tests/Performance100/LiveCheck.cjs --self-test
./Tests/Performance100/Native.ps1 -Tag NativeRepeat -Measure
./Tests/Performance100/Frames.ps1 -Windows $Windows -Baseline $Windows96 -Tag FramesRepeat -Rounds 4
./Tests/Performance100/LiveBuild.ps1 -Build -Windows $Windows -Tag ProbeRepeat
./Tests/Performance100/Live.ps1 -BuildTag ProbeRepeat -Tag ClockRepeat -Readback
```
