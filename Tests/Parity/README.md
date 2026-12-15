# Native parity with 12.9

Run from the repository root on Windows x64 with PowerShell 7, Visual Studio C++ tools, the Windows SDK, Git and tar.exe. Local history must contain the 12.9 commit `9d9700c0d2064f18b799a2eddd098f0e7513a37a`. The reference used MSVC 14.44.35207 and SDK 10.0.26100.0.

```powershell
./Tests/Parity/Run.ps1
./Tests/Parity/Run.ps1 -Reference
```

The first command checks the working tree. Repeat it for a fresh build. The second reproduces [Golden.csv](Golden.csv) using the pinned Git export on both sides. Both check the tracked rows without rewriting them. Each invocation creates `Saved/Parity/<unique ID>`. Use `-Tag Name` for a fresh named directory.

[Run.ps1](Run.ps1) builds the current core as a separate translation unit with MSVC C11, `/O2 /fp:strict /MD`. The [DLL adapter](Candidate.c) exposes its public functions. The [reader](Parity.c) compiles the original source independently and uses its private names and byte offsets. Only the historical export requires the old folder name.

## Coverage

- Seeds 91638 and 91932 cover all six live rules and controls 1 and 2. Sea 306 repeats Shore. Sea 71003 covers all ten additional native research rules and controls.
- Compare all 2,891,044 bytes of context followed by history at genesis and every tick through 11,760. Reconstruct from seed at 9,600 and continue in batches. Replay a copied 11,520 checkpoint to 11,679, then advance the raw context to 11,760. This checks native reconstruction. Packaged save formats and the Unreal clock have separate tests.
- Each of the 216 rows records SHA-256 of those bytes. The remaining columns include the RNG, save checksums and 32-bit FNV-1a diagnostics. `final` covers the same bytes as SHA-256 for comparison with [the 12.9 archive](../ReturnNative/Expected.csv). `events` accumulates world events, tide beats and observer entries each tick before ring wrap.
- `predictions` accumulates reconstructed pre-learning estimates and stored post-learning values for decisions with an incoming and surviving actor. The reader checks the resulting prediction error bit for bit. The estimate itself is temporary. Weights, traces and actions summarize the live controllers at each checkpoint. The byte comparison also covers inherited weights, decision inputs, memory and inactive slots.

## Locate a difference

Read `Error.txt` for the first differing seed, rule, tick, path, byte offset and hex values. Actor differences include the slot, ID and offset within the 12.9 Mote. Every run first flips one bit of a hidden trace in a disposable world and requires that diagnosis in `Negative.txt`. For a golden mismatch, compare the reported column in `Actual.csv` with the same row from a fresh `-Reference` run. Keep the original rows and inspect the toolchain in `Build.json`.
