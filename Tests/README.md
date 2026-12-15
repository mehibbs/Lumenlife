# Choosing a check

For the current live game, start with the [Deep Time build checks](../Notes/Build.md#deep-time). The [native engine suite](EngineNative/README.md) compares against a continuous control. [Simulate tests](Simulate/Run.ps1) cover real engine processes and clients using fresh isolated profiles. The older checks below also cover archived studies.

Start with `./Scripts/BuildCore.ps1 -Test` in PowerShell 7 from the repository root. It builds the C library and runs [Check.c](Check.c) along with the native regression suite. For byte comparisons against the archived simulation, follow the [parity instructions](Parity/README.md).

To check the observer without opening Unreal, run `./Tests/Observation/Run.ps1`. The [observation fixture](Observation/Observe.cpp) follows a birth into replay, returns to a fractional tick and checks that the live world and history stayed intact.

The [save compatibility test](SaveCompatibility/README.md) writes manual saves with the 12.9 clock and restores each one in a fresh process. Use a full checkout so Git can supply the original source.

For the full game, follow the [build and package steps](../Scripts/README.md) through the observation check on the Windows archive.
