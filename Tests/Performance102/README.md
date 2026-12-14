# Paired Shipping frame check

Use PowerShell 7 from a clean candidate checkout. Supply the packaged Windows directories and the verified SHA-256 of the previous release's inner Shipping executable. The candidate must be built from the current HEAD. Sealing records that commit, both executable digests, the schedule, the reader hashes and the archived endpoint inputs. It starts no games.

```powershell
$gate = './Tests/Performance102/Run.ps1'
& $gate -Check
& $gate -Stage Seal -Tag Gate102 -Windows $Windows102 -Baseline Saved/Weight101/Windows -ReferenceSHA256 18e5bbdd0549bcecceb572c3e2c8fc23f6da5205c5236c83e87ccc9a62bd1d14
& $gate -Stage Measure -Tag Gate102
& $gate -Stage Report -Tag Gate102
```

Only **Measure** launches games. Reserve an idle Windows host with full process visibility. Use a fresh tag per session. **Report** rechecks the raw files offline.

Each pair runs the same rule, seed and speed in each package. The second round reverses the order. At 1920 × 1080 with sound off, the fixed-step workload starts at tick 9600 with 90 warm draws and 720 intervals. An overlap repeats both arms, up to three attempts. A slow interval stays in the data.

| Rule | Full | With `-Quick` on Seal |
|---|---|---|
| 3 Ordinary | Quiet and busy ¼×, busy 1× | Busy 1× |
| 4 Second Nature | Quiet and busy ¼×, busy 1× | Busy 1× |
| 100 Working Shore | Busy ¼× | Busy ¼× |
| 101 Body study | Busy ¼× | Busy ¼× |

Use **Quick** for observer-only changes. It requires 16 clean launches instead of 32. Quiet uses 91932 and busy uses 91638. Both builds must reproduce the population range, tick, quality and reported state hashes. The archived references are the 10.0 native endpoints for rules 3, 4 and 100 and the two verified 10.1 Shipping results for rule 101.

See `Saved/Performance102/<tag>/Trials`. `Frames.csv` retains every attempt and `Frames-ms.csv` preserves frame order. `Pairs.csv` and `Summary.csv` use clean pairs. `Hashes.csv` records the CSV and executable hashes and candidate HEAD. A cell fails when the median of its two paired p95 percentage changes exceeds 10%. A failure preserves the tables. These fixed steps do not establish sustained live-clock throughput.
