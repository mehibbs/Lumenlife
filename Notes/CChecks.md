# Checking native C

Use PowerShell 7 on Windows x64 with Git and the [native build prerequisites](Build.md#build-on-windows).
From the checkout root, run `./Scripts/CChecks/Install.ps1` once. It downloads the
[LLVM 21.1.8 Windows archive](https://github.com/llvm/llvm-project/releases/tag/llvmorg-21.1.8)
(943 MB) and extracts only clang-format, clang-tidy and the resource headers under
`Saved/CChecks`. Use `-Archive <path-to-tar.xz>` for an existing download. No PATH,
Git hook or system installation changes are needed.

```powershell
./Scripts/CChecks.ps1 -Apply  # Format edits before staging
./Scripts/CChecks.ps1         # Check formatting and lint, as in CI
```

Formatting covers [growth.h](../LumenCore/Core/growth.h), [brain.h](../LumenCore/Core/brain.h)
and [engine.c](../LumenCore/Core/engine.c). Apply uses
unstaged Git hunks and skips deletions. Clang can extend a range to the enclosing
statement. Review `git diff`. The command refuses staged changes in the file.
Read-only checks cover the whole opted-in file and never apply lint fixes.

The [format rules](../Scripts/CChecks/.clang-format) keep include order and skip macro
bodies. Before adding a file to the list in [CChecks.ps1](../Scripts/CChecks.ps1),
review its macros and tests that rewrite scratch copies. For the first mechanical
pass only, supply the exact path of a clean file, as in
`./Scripts/CChecks.ps1 -Apply -WholeFile LumenCore/Core/growth.h`.
Keep generated code, third-party files, historical fixtures and
Unreal C++ outside this list.

The learner supplies named `LL_TEST_*` hooks to instrumented studies. The world
uses unique `/* TEST:... */` comments that scripts replace in scratch copies.
Keep those sites on the same side of the operation they observe. After a move,
rerun the affected studies and the [12.9 comparison](Refactor.md). Formatting
checks alone cannot detect an observation taken a tick early.

The [lint rules](../Scripts/CChecks/.clang-tidy) run on LumenCore.c, Probe.c and
BlueprintField/Reader.c with their real includes and lab defines. Suspicious
semicolons, memset calls and rounding patterns fail the check. Size comparisons
are advisory, including the existing world footprint assertion in each context.
Review findings individually. MSVC C11 `/fp:strict` and the native regression
tests remain the reference for behaviour.

## Reviewing an upgrade

Compare the [pins](../Scripts/CChecks/LLVM.psd1) with the
[upstream release record](https://api.github.com/repos/llvm/llvm-project/releases/tags/llvmorg-21.1.8).
Record the tag's `published_at` and Windows x64 archive's `updated_at` in UTC.
Wait seven full days from the later timestamp. Both tools come from this one asset.
Verify its SHA-256 against the release asset's `digest` before extracting. Review
the two executable hashes with `Get-FileHash -Algorithm SHA256` before running
either tool. Update version, source, timestamps and all three hashes together.
Never accept new hashes merely to clear a mismatch.

Run `./Tests/CChecks/Run.ps1` for the age, pin, error, formatting and lint tests.
The write tests use a scratch repository under Saved. CI uses `-ReadOnly` for
the pin tests and then runs the normal read-only checks.
