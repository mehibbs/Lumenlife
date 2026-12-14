# The Long Shore · independent review

**10.7 keeps the 10.6 Windows game and save format.** We saw no repeatable same-rule slowdown that justified a change to the game. All 16 [matched frame comparisons](Data/10.7/Frames/Summary.csv) with the preserved 9.6 game stayed within the 10% limit. Paired p95 changes ranged from −1.20% to +1.66%. The four playable rules recovered their own two-hour histories. Ordinary wild remains the default.

## Where the time went

The [first pass](Data/10.7/Modes/Modes.csv) repeated the 9.7 protocol with 64 clean launches. The full comparison used four alternating pairs per cell. It retained 256 launches and repeated three pairs after detecting other activity. The same seed can produce different populations under different rules. These five comparisons exceeded the 10% p95 guide in both passes.

| Workload | First pass | Repeat | Same rule, 10.6 against 10.5 |
| --- | ---: | ---: | ---: |
| Working Shore against ordinary, busy ¼× | +26.23% | +50.89% | +0.22% |
| Working Shore against ordinary, busy 1× | +11.44% | +19.47% | −0.41% |
| Body study against Working Shore, quiet 3× | +15.66% | +10.96% | +0.77% |
| Body study against Working Shore, busy 3× | +10.47% | +14.39% | +0.49% |
| Body study against Working Shore, quiet 10× | +28.43% | +27.56% | −0.03% |

The [follow-up](Data/10.7/FollowUp/Summary.csv) repeated those cells and held the rule fixed across releases. We discarded an interrupted session after a power change and restart. We also repeated a pair with detected overlap and replaced one [whole round](Data/10.7/FollowUp/Excluded.csv) because another job ran during it. The repeated timings show substantial variation. The matched controls give no evidence that the new map caused the differences.

On the quiet 10× route, the body study ran with 30–36 animals against 3–7. Across eight [native repeats](Data/10.7/Review/Windows.csv) the median raw tick cost rose 419% there and 29% in the busy sea. In the [fixed pose comparisons](Data/10.7/Review/Poses.csv), the same starting bodies and loads stayed inside the 20% native limit. All same-rule native medians passed too. A constructed sweep at 320 coincident lights took about 136 µs at the median, against 0.83 µs for one light. That is a stress test.

### Does 10× keep up?

All [ten elapsed-time windows](Data/10.7/Live/LiveSummary.csv) delivered the expected ticks to within one tick over at least 30 seconds. Rates were 159.970–159.998 ticks/s. The separate reader matched the decision order, including the encounter with Tavi. Nine windows included a clamped frame. Catching up on simulation time can still leave a visible pause.

The fixed-step test advances the simulation by 10/60 of a second per draw at 10×. The busy 10× windows missed 160 ticks/s in two of four social runs, two Working Shore runs and all four body runs. These are the medians of the four run statistics. Tail counts sum the four 720-frame samples.

| Busy 10× | Mean ms | p50 ms | p95 ms | p99 ms | Over 33 / 33.333 ms | Ticks/s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Ordinary | 14.85 | 14.91 | 20.06 | 21.29 | 0 / 0 | 179.58 |
| Second Nature | 16.67 | 17.08 | 21.51 | 22.91 | 0 / 0 | 159.94 |
| Working Shore | 16.64 | 17.09 | 21.65 | 23.17 | 0 / 0 | 160.25 |
| Body study | 18.99 | 18.93 | 23.06 | 24.27 | 0 / 0 | 140.44 |

The [draw breakdown](Data/10.7/Draw/Draw-stages.csv) puts geometry generation at 2.47–2.66 ms per frame and upload at 2.51–2.80 ms across the four busy 10× ordinary and social trials. [Game, render and GPU counters](Data/10.7/Engine/Frames.csv) can overlap. Adding them would overstate elapsed frame time.

## Returning to an old shore

In the [instrumented Shipping build](Data/10.7/Live/LiveOperations.csv), restoring Sea 709 at tick 9,600 took 297–358 ms across the four rules. Tick 115,200 took 5.60–5.91 s. The allocated rewind ring stayed at 92,420,576 bytes. Ledger capacity rose from 114,720 to 229,408 bytes. Each rule returned from 115,199 and continued to 116,080 with the expected history. These are single packaged observations per age and rule. The [separate clock check](Data/10.7/Review/Long.csv) repeats the routes in reverse order.

The [observer measurements](Data/10.7/Engine/Operations.csv) include the wait for the next game tick after the view was ready. The historical Places controls took 421–466 ms. Opening site history took 0.20–0.29 ms. In the two journey worlds the Places book took 558–569 ms, followed by 140–179 ms to show a live trip. Reconstructing the separate recording took 2.44–2.59 s. It can be cancelled. The headless 150,000-row family query took 5.31 ms on first open, excluding drawing.

The host used a Ryzen 7 7735HS, 31.19 GiB usable memory, an RTX 4070 Laptop GPU, driver 552.44, the Acer power plan, Unreal 5.8.4, MSVC 14.44.35207 and SDK 10.0.26100.0. Offscreen measurements used 1920 × 1080 with 90 warm frames and 720 measured intervals at 100%, 100%, 87% and 75% resolution for ¼×, 1×, 3× and 10×. These short repeated windows cannot establish longer-session performance, physical display latency or performance on other machines.

**What can change while the same sea is being watched?** Reopening a save should recover its rule, cursor, family and material history. Replacing the world should give the observer a new run identity. Two views can show different numbers of journeys if they use different places or periods. A shorter interval, a missing cause or an empty map cannot establish loss of a service.

The [reader](../Tests/Performance107/Run.ps1) measures the four playable wild modes in the 10.6 game. Ordinary wild is rule 3, Second Nature is 4, Working Shore is 100 and the body study is 101. The [9.7 review](Performance97.md) kept the 9.6 runtime. The native sources under `Bridge` and `Source/ThirdParty/Lumen` are identical at 10.5 and 10.6. Separate builds of those two revisions measure repeatability. A speed difference between them cannot establish a change to the simulation.

## What the earlier checks leave open

| Evidence | Limit on interpretation |
| --- | --- |
| [10.0](Performance100.md) found three Working Shore frame comparisons over 10%. The clock correction recovered elapsed ticks after short stalls. | Population and camera can diverge. Preserving every decision does not rule out a frozen picture. |
| [10.1](Build.md#101-performance) cleared the paired native check for both repetition counts. Quiet 10× frame p95 rose 27.57% with 30–36 animals in the body study against 3–7 in Working Shore. | Quiet and busy name the original workloads. They need not retain that ordering under a new rule. Keep the matched hand inputs as a separate comparison. |
| [10.2](Attempts.md) added a bounded encounter search. [Drift](Flow.md) and [crossing](Crossings.md) use separate study copies. | The ordinary frame comparisons exclude opening these viewers. Rules 103 and 104 have no player save round trip. |
| [10.5](Renewal.md) distinguishes a joint on death from a living contribution. [10.6](Districts.md) records travel. The [interruption tests](Settlement106.md) did not establish dependence between districts. | A live map reads the retained window. The recorded pair uses fixed centres, enrolment and verified guest receipts. Neither a repeat visit nor a journey establishes a city. |
| [10.6 frame comparisons](Data/10.6/Performance/Frames.csv) retained four overlapping launches and accepted 32. | Two clean orders per cell outside Places do not measure the time to assemble a route, build a long family list or reconstruct a two-hour save. |

## Reproduce

Check the published data offline from the repository root with Node.js 24.

```powershell
node Tests/LongShore/Check.cjs
node Tests/Performance107/Check.cjs Notes/Data/10.7/Review
node Tests/Performance97/Check.cjs Notes/Data/10.7/Native Native
```

For new measurements point `$Windows96`, `$Windows105` and `$Windows106` at the original archived Windows directories. The paired frame runner checks their executable hashes. Use fresh tags and one command at a time on an otherwise idle machine. The two diagnostic builds use separate scratch directories and the same 10.6 cook.

```powershell
./Scripts/BuildCore.ps1 -Test
./Tests/Performance97/Frames.ps1 -Windows $Windows106 -Tag Modes107 -Rounds 4
./Tests/LongShore/Frames.ps1 -Windows $Windows106 -Baseline $Windows96 -Tag Full107
./Tests/LongShore/Frames.ps1 -Windows $Windows106 -Baseline $Windows105 -FollowUp -Tag Repeat107
./Tests/Performance100/LiveBuild.ps1 -Windows $Windows106 -Tag LiveProbe107 -Build
./Tests/Performance100/Live.ps1 -Tag Live107 -BuildTag LiveProbe107 -Body -Rounds 2 -Readback
./Tests/Performance97/Native.ps1 -Tag Native107
./Tests/Performance97/BuildProbe.ps1 -Windows $Windows106 -Tag Engine107
./Tests/Performance97/Probe.ps1 -Windows Saved/Engine107/Windows -Tag Engine107 -NativeTag Native107 -Rounds 2
./Tests/Performance97/BuildProbe.ps1 -Windows $Windows106 -Tag Engine107 -Draw
./Tests/Performance97/Frames.ps1 -Windows Saved/Engine107/Draw/Windows -Tag Draw107 -Study Draw -Rounds 2
```

Use the [Windows native toolchain](Build.md#build-on-windows), PowerShell 7, Node.js and a Git checkout with the pinned commits available locally. The exports in [Prepare.ps1](../Tests/Performance107/Prepare.ps1) pin 9.7, 10.0, 10.5 and 10.6. The 10.0 DLL supplies the historical pose control. The game clock comes from 10.6. Only copies of the profiling sources and headless adapter are instrumented or extended.

Run from the repository root. Give each sequence a new tag. Only the first command builds and checks short fixtures without timing. The other three stages need an idle host, full process visibility and exclusive use through completion. Run the [original Shipping comparison](Performance97.md#reproduce-or-audit) separately. The native sequence does not launch Unreal.

```powershell
./Tests/Performance107/Run.ps1 -Tag ShoreReview -Phase Prepare
./Tests/Performance107/Run.ps1 -Tag ShoreReview -Phase Reference
./Tests/Performance107/Run.ps1 -Tag ShoreReview -Phase Native
./Tests/Performance107/Run.ps1 -Tag ShoreReview -Phase Clock
node Tests/Performance107/Check.cjs Saved/Performance107/ShoreReview/Review
```

The [offline check](../Tests/Performance107/Check.cjs) also accepts a copied Review directory. Run `node Tests/Performance107/Check.cjs --self-test` to exercise the archived references and rejection cases alone. The values printed from 9.7 during preparation belong to that earlier archive.

The runner checks binary and harness digests between jobs. It samples known interfering processes before launch, at roughly one-second intervals and after exit. A detected overlap rejects the whole job including both orders. The log retains all attempts and LF-normalised CSV hashes. Three contaminated attempts stop the stage. A process error, invalid replay, missing row or changed checksum stops the comparison. Slow observations stay in the data. Short jobs, thermal limits, changing clocks and unrelated programs can escape the monitor. Process memory counters omit GPU memory.

## Read the measurements

1. **Reference.** The original 9.7 plain and instrumented programs run first against the original core. The checker compares the order, population range, decisions, random state and world, tide and social checksums with the earlier records.
2. **Whole worlds.** [Native.c](../Tests/Performance107/Native.c) starts at tick 9,600 in Sea 91932 and Sea 91638. After one untimed round, eight rounds reverse the order of each pair. Raw and history batches alternate, with eight quiet and two busy batches per estimate. Each traverses 2,160 ticks. Separate history steps supply the tails, 720 sampled population counts, total body-ticks and held ticks. Copying at 11,520 and replaying through 11,679 must reproduce all context and history bytes. The 9.7 control has a shorter context. Its unused suffix must stay zero.
3. **Comparisons.** Cells 0–1 compare 9.7 with 10.6 under rules 3 and 4. Cells 2–5 compare 10.5 with 10.6 under 3, 4, 100 and 101 respectively. Cells 6–7 compare 3 with 100 and 100 with 101 within 10.6. The last two include ecological divergence. The checker prints minimum, median and maximum within-pair percentage changes. Above 20% in either median merits investigation. The eight rounds repeat the same two trajectories. Their ranges are descriptive, with no inference to new seas.
4. **Parts of a tick.** A separate executable times grid construction, sensing, response, the contact loop and material completion. These include timer overhead and omit other phases. The [10.1 fixture](../Tests/Performance101/Native.c) repeats the first six loaded inputs in Sea 91638 intact and detached. Normal pickup remains enabled. It subtracts empty brackets and uses both repetition counts. Rule 101 compares against matched rule 100 inputs. [Dense.c](../Tests/Performance107/Dense.c) isolates the existing one-sweep geometry with one and 320 eligible lights at the same point. The latter is a stress case. It supplies no estimate of contact frequency in a wild sea.
5. **Clock.** [Clock.cpp](../Tests/Performance107/Clock.cpp) visits Sea 709 twice in reverse rule order. At 9,600 and 115,200 it exports a manual save, rejects a mismatched rule, runs the normal checked restore and re-exports to a different file. File contents must match exactly. The tests compare every ledger field and the full native context and history with uninterrupted stepping. Each of eight jumps back to 115,199 must reconstruct 159 ticks, leave the live world intact and return to 115,200. A separate jump reaches the full 4,800-tick limit before continuing to 116,080. The two restores per age and rule give individual observations. The eight adjacent rewinds share the same loaded world.
6. **Observer.** Family includes the time-limited ledger read and default query. The [large family](../Tests/Performance107/Family.h) uses the 150,000-row generator from the game, an initial copy and query, then 20 reopen and filter trials. Places runs the real reader in eight-step slices without waiting for intervening draws. Site history includes selection. Map time starts from a loaded book. The [journey recording](../Tests/Performance107/Stories.h) separately measures reconstruction, map build and a clip seek. All times are elapsed microseconds in the headless process. File encoding, allocator and container details differ from Unreal. The numbers exclude first paint, graphics, audio and display latency.

### Regression stops

| Sea and rule | What must survive a reload |
| --- | --- |
| 71003 ordinary | Finn #105 holds #118 at 12,584. His death at 12,585 rejoins #115. Guest #148 uses the shade at 13,894. Rewinding hides both later events. |
| 71028 social | The 9.7 Places control at 9,720 retains the 1,043-tick vacancy for #89’s selected visit. |
| 71012 social | Between the last presence at 19,644 and return at 21,712, the circle at #95 is empty for 2,067 ticks. Seven pieces are shared at the later visit. The 2,122-tick pair-midpoint measure uses a different centre. |
| 71014 ordinary | A camera jump recovers #312 at 22,017 in the second era. The recording at 23,203 must match 11 checkpoints, 28 receipts and eight journeys, including #280 with #91 and #324 in the opposite direction. |

## Capacity inherited by the next release

- The current pools allow 256 living slots, 192 fronds with three links each and 320 lights. [Rule 101](BodyMechanics.md) allocates a fixed capacity among two to four pairs. There is one grip pressure and one held piece. Bias, reach and power are inherited. Support and tilt change with the load. Terrain under individual toes, independently controlled appendages and new topologies are outside the model. [The field comparison](BodySelection.md) found lost shared shade and did not establish selection for a gait.
- A 2,833,280-byte context plus 53,660 bytes of history occupies 2,886,940 bytes per stamp. Thirty-two stamps carry 92,382,080 bytes before container overhead, up 82,048 bytes from the 9.7 payload. The five-minute replay limit is shorter than the ring's full span. The event ring holds 512 entries. Schema 106001 checks a reconstructed candidate from seed and rule. Its seven-day resume ceiling is a format limit. The two-hour workload does not establish performance at that ceiling.
- A life row takes 112 bytes on the tested ABI. The synthetic rows alone occupy 16,800,000 bytes. Ledger payload counts used rows. Track capacity counts point and hold vectors. Reel, working buffers and rewind payload are separate. Process snapshots include the adapter, independent verification state and retained allocations. They do not identify transient allocation counts or establish absence of a leak.
- The map shows at most eight sites and 32 journeys. It counts other exits and keeps 16 recent exit records. The [recording](Build.md#cities-of-the-tide-verification) retains 15 temporary native stamps totalling 42,499,200 bytes. A truncated or unavailable map stays distinct from an observed zero.

The review makes no production change. A cost over the threshold calls for a repeat on the same inputs. Any isolated change would need the same hashes and pictures, a repeat in both orders and at least 5% improvement in both mean and p95 on the affected workloads. Stop after one full repeat if the gain is inconsistent. No latency result alone supports raising a capacity or changing the default rules.
