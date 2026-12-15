# Restoring 12.9 manual saves

Run from a full checkout on Windows x64 with PowerShell 7, Git, tar.exe, MSVC Desktop C++ tools and a Windows SDK. Local Git history must include 12.9 at `9d9700c0d2064f18b799a2eddd098f0e7513a37a`. No installed game or existing saves are needed.

```powershell
./Tests/SaveCompatibility/Run.ps1
```

[Run.ps1](Run.ps1) creates a fresh `Saved/SaveCompatibility/<id>` directory (about 245 MB). Supply `-Tag Name` to choose an unused name. Keep generated profiles, snapshots and archives local. [Golden.csv](Golden.csv) contains only the release revision, case identifiers and SHA-256 digests. The runner compares `Actual.csv` with it without rewriting the reference.

The writer compiles the unmodified 12.9 core, clock, ledger, memory sources and [standalone adapter](../ShoreReplay/Standalone.h) from a Git archive. It advances straight through each case, exports a manual save and records three binary snapshots. Each snapshot contains the entire native context followed by `LLHistory`. The last three digests cover the saved tick minus 159, the saved tick and the saved tick plus 480.

For each file a fresh [reader](Clock.cpp) built from the working tree stages a copy under the current clock's isolated proof folder. It checks focus, exact re-export bytes, cursor, live tick and ledger completeness. It compares context and history bytes at restore, rewind, return and continuation. The 12 cases cover all six live rules and the older rule 2, including focus changes at the same tick, seed 709 and two Two Lights seas.

An extra Two Lights profile tests rejection of a changed payload with a recomputed filename CRC. It then flips one expected history bit in memory. The runner requires a failure at history byte zero in `Negative/Negative.txt`. Other mismatches fail the run. Use the case directory, tick and first differing byte to investigate.

This exercises native compatibility with the standalone file and container substitutes. Packaged file handling, autosave rotation and automatic migration between release folders are outside this check.
