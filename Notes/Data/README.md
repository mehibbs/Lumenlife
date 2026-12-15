# Reading the study archives

These folders group recorded results by release and study. Start with [A Light Between Us](../Transmission.md#one-light-in-a-crowd), then open [LightExamples.csv](9.5/Transmission/LightExamples.csv).

For seed `71001`, tick `257`, receiver `5` and sender `13`, compare the `intact` and `mask` rows. The `turn` column changes sign. The `food` column stays at zero.

Follow the [reproduction instructions](../Transmission.md#reproduce) and run `./Tests/Transmission/Run.ps1 -Smoke -Check` from the repository root. The [runner](../../Tests/Transmission/Run.ps1) checks both ecologies for this seed and writes the new run under `Saved/Transmission-smoke`.
