# Native repeatability at 12.9

Use PowerShell 7, MSVC x64 with a Windows SDK, Node.js and a checkout with local annotated tags v11.2 and v12.8. The first command compiles pinned Git exports in a fresh directory and checks short deterministic windows. It does not read a performance counter.

```powershell
./Tests/ReturnNative/Run.ps1 -Tag Return129b -Phase Prepare
```

The [10.7 method](../../Notes/Review107.md) pairs two independent DLLs. The v11.2 and v12.8 trees for Bridge and Source/ThirdParty are identical, including the history code. The clock source changes only save names and format metadata. These are repeatability measurements of equivalent native work. Do not attribute a difference to a new simulation or extrapolate it to packaged frame rates. There are no separate arms for intermediate releases.

The executable compiles another copy of the core to supply uninterrupted reference states. Each DLL builds the corresponding release clock, ledger and memory sources against the same headless container adapter. Each raw batch must reproduce the complete native context. Each history batch, copy, reconstructed image, clock seek and return is checked byte for byte, including history. The clock path uses the real rewind ring. No save files, graphics, live scheduling, engine allocator or hardware input are involved.

## Controls

[Expected.csv](Expected.csv) retains only state and workload columns from the 11.2 [native window protocol](../../Notes/Data/11.2/Performance/Native/Protocol.md), compiled at playable source `3ccbf0ce1f7692c1960e70da96de855d7752b2ed`. The measured archive's Windows.csv SHA-256 was `7194D319B8CB54D263E97404758F79D9425EBF6A05E3D5AE163D149426B8CB59`. Select the version 112, arm 1 row for each seed and rule from SmokeWindows.csv and Windows.csv after confirming these fields agree in every round. Checkpoint hashes cover context followed by history. Runtime comparisons also check the underlying bytes.

- Smoke uses ticks 160–416, two rounds and one raw and history batch per arm. Native copy and replay go from 176 to 335 as in 11.2. The actual clock uses its stamp at 160 to reconstruct 319.
- Full windows use ticks 9,600–11,760. Both paths reconstruct 11,679 from 11,520. Each of 91932 and 91638 covers rules 3, 4, 100, 101, 110 and 112. Warm each pair once, then run eight rounds in reversing arm order, also reversing across seeds. Alternate raw and history batches with eight of each on 91932 and two on 91638. Count completed body-ticks, held ticks and decisions. The population bounds use 720 draws after 90 warm draws.

## Exclusive use

Run only the Native phase on an assigned, idle, powered host with process visibility. Keep the prepared tag and checkout unchanged. Report audits the existing files offline.

```powershell
./Tests/ReturnNative/Run.ps1 -Tag Return129b -Phase Native
./Tests/ReturnNative/Run.ps1 -Tag Return129b -Phase Report
```

Inspect Saved/ReturnNative/Return129b for the seal, build, process lists, power digest and job receipts. A contaminated attempt repeats the whole sequence, including both orders. Stop after three contaminated attempts or a process, parity or power failure. Keep valid slow observations. Process polling can miss short jobs and thermal changes.

Summary.csv reports microseconds per tick for raw, history and individual tick quantiles, and per operation for copy, native reconstruction and complete clock seek. A seek includes its own copy and reconstruction. Do not add these costs together. Investigate any median of the eight paired percentage changes over +20%, even if one order is faster.
