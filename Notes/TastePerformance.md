# The native cost of two foods

The [native comparison](../Tests/TastePerformance/Run.ps1) separates three questions. Did a change affect an existing rule? What does mixed digestion cost on the same physical inputs? How much work do two freely diverging seas actually do? The [protocol](Data/11.2/Performance/Native/Protocol.md) fixes the workloads, repetitions and 20% investigation threshold.

## Reproduce the checks

Use PowerShell 7, Node.js, MSVC x64 and a Windows SDK. Run from a Git checkout containing v11.1 and the desired candidate commit. The native inputs must match that commit. Start with a fresh tag.

```powershell
./Tests/TastePerformance/Run.ps1 -Tag Taste112a -Phase Prepare
```

Preparation exports both cores to `Saved/TastePerformance/Taste112a/Bin`. It uses the [same DLL adapter](../Tests/BlueprintPerformance/Adapter.c) for both. A third, separately compiled copy of the candidate provides reference states and meal receipts. `Seal.json` records the two source revisions, compiler, SDK, options and hashes of binaries, test sources and historical controls. Preparation runs no timers.

The short check covers both comparison orders, all five old rules and the new rule, 48 window rows and 12 matched rows. In Sea 71038 the inputs at ticks 960 and 973 give the same physical world hash after the step with either rule. The former has no solitary meal and the latter has two unchanged offers. From the same world hash `3593752462` at 1,001, one changed offer at 1,002 gives world hash `754891718` under rule 110 and `1655843010` under 112. This verifies a difference at one meal. It says nothing about elapsed cost or food preference.

An untimed observer check follows Sea 71038 to the [recorded checkpoints](../Tests/MealCore/Expected.csv) at 1,920 and 9,600. The later stop has 35,719 decisions, 11 digestive changes at birth, 796 solitary meals and 330 pushes. Of 387 changed offers, 193 increased the amount absorbed and 178 decreased it. In the other 16 cases the eater reached its energy cap with either offer. Those 16 meals still paid energy.

The native context remains 2,837,384 bytes in these two builds. A history adds 53,660 bytes per stamp. The payload for 32 stamps is 92,513,408 bytes. The 112 state uses storage that the social interpreter leaves inactive in this rule. The measured process also holds the DLLs, controls and comparison copies.

## Measure on an idle host

Use the prepared tag with unchanged code and tools. Reserve the host for the whole Native phase with stable power and full process visibility. Only this phase uses the performance counter. Report checks the recorded files without running a simulation.

```powershell
./Tests/TastePerformance/Run.ps1 -Tag Taste112a -Phase Native
./Tests/TastePerformance/Run.ps1 -Tag Taste112a -Phase Report
```

The runner checks the active power plan before and after each job, monitors competing processes and keeps every attempt. A detected overlap repeats the full affected job with both orders. Three contaminated attempts, a power-plan change, failed process, changed seal or invalid result stop the sequence. Keep the failed directory. Monitoring can miss short overlaps and thermal changes. Prepare a fresh tag after resolving the cause of a stopped sequence.

## Read the evidence

- **Windows.csv** has 192 rows. Cells 0 through 4 compare 11.1 with the candidate at rules 3, 4, 100, 101 and 110 respectively. Cell 5 compares 110 with 112 within the candidate. Both seeds start at 9,600. Raw and history times are microseconds per tick. Copy time covers one complete stamp. Replay time covers all 159 ticks. The single-step history samples supply the tails.
- **Work counts** come from a separate trajectory checked against native history every tick. Decisions count sensing opportunities. No new sensory input is enabled. Nonzero and diet count body-ticks with nonzero growth and digestive instructions respectively. Growth and diet edits count changes at budding. Contacts count solitary meals including zero return. Grants count positive absorption. Pushes count resolved shaft movements of lights.
- **Offer and credit** columns apply to rule 112. `changed` counts offers that differ from ordinary before the cap. `gain`, `loss` and `masked` divide these into larger, smaller and unchanged absorption against the ordinary offer at the same pre-meal energy. `capped` counts all actual offers above remaining capacity, including any unchanged offers.
- **Matched.csv** uses the candidate DLL for both arms. A is 110 and B is 112. The [reader](../Tests/TastePerformance/Matched.inc) preserves the complete rule 112 physical input, including inherited growth, and clears only taste data and changes the two rule identifiers on the 110 copy. Each sample starts again at that input. Kinds 0, 1 and 2 mean no solitary meal, unchanged offers only and at least one changed offer. All are measured separately at two and four cycles. The counter columns are totals. Subtract the empty total from each arm and divide by the matching call count and counter frequency to obtain seconds per step.
- **NativeJobs.csv** records order, process memory, detected overlaps, accepted and rejected attempts, both revisions and SHA-256 over each CSV with LF endings. The report gives paired percentage changes as minimum, median and maximum, plus each arm's median in microseconds. A positive change means the second arm took longer. The free comparison includes differences in population and activity.

To check a retained archive independently, keep the job log, both accepted CSVs and any numbered rejected CSVs together. The checker also matches the five unchanged rules to the [11.0 native records](Data/11.0/Performance/Native/Windows.csv). It can check the short fixture separately. Smoke files cannot pass the measurement checks.

```powershell
node Tests/TastePerformance/Check.cjs Saved/TastePerformance/Taste112a Smoke
node Tests/TastePerformance/Check.cjs Saved/TastePerformance/Taste112a Native
```
