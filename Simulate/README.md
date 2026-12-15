# Lumenlife · Simulate 14.0 preview

Run **Simulate.exe** in the complete Windows folder. A fresh installation starts one randomly seeded Wild sea at 100×. Reopening an existing sea pauses at the latest saved instant. **New sea** picks a fresh seed and replaces the current sea after confirmation. You never have to choose a habitat, rules or seed.

## Watch the present

- Choose **Pause** or **Run**. Pick 1×, 10×, 100×, 300× or Max. The measured speed shows how quickly the sea is actually advancing. Max can use a full CPU thread. The simulation continues when minimised.
- Compare **Population**, **Traits** and **Shore**. Hover over the graph to read a sample. **All time** covers the run. **Recent** holds up to about 17 minutes of world time.
- **Deepest generation** counts the highest birth depth in this era even when that individual has died. Founders begin at one. If the entire population dies, a new era begins with new founders. A founding line counts only while it has a living member.
- The trait bars compare the current population mean with the very first founders, marked by thin strokes. A change can reflect which families survived, a new era or changes within a line. The bars alone cannot establish an improvement.
- The map shows Lumes in mint and fronds as short strokes. Gold marks a held or connected frond. Links count current connections. Joins, shared uses and repairs are cumulative observations under the existing Wild rules. They cannot establish deliberate construction.
- Click a Lume on the map to pause and select it. Choose **Open in 3D**. Explore starts paused. Use **Space** to advance, **5** to follow the selection and **F11** to return to Simulate. The dashboard waits while Explore owns the live sea. It returns paused.

## Keep one sea

**Save** replaces the current checkpoint. The dashboard also saves periodically while running, before opening 3D, after a successful return with progress and on normal close. Keep both programs open during the transfer. If Explore fails to return a verified result, the dashboard keeps its pre-visit checkpoint. A new sea replaces the previous one, including the charts.

This preview stores a compressed current checkpoint and one recovery copy under `%LOCALAPPDATA%\Lumenlife\Simulate140`, protected for the current Windows user. It leaves older game saves alone. The size shown counts those two files. A temporary write and the separate 3D profile use additional space. The files belong to this preview. Keep the matching build.

Long-term charts retain up to 2,048 uniformly spaced points. Each time that buffer fills, the spacing doubles. Recent history keeps the last 256 four-second samples and the field notes retain 32 milestones. World state, family data and summary readings persist. There is no full-run recording. Short 3D rewind begins when the visit starts.

This spike stops at seven simulated days or slightly before 200,000 recorded lives, whichever comes first. At a sustained 300×, seven simulated days take 33 minutes 36 seconds. Earlier save imports, historical 3D visits and new behaviours are outside this preview.

## Build and check

From the repository root use the Windows build prerequisites, the .NET Framework 4.8 desktop runtime and its C# compiler. Use fresh archive and proof paths. Compile the game before packaging. Build the desktop pair together because the handover relies on identical layouts.

```powershell
./Scripts/Build.ps1 -Phase Compile -Tag DeskCompile
./Scripts/Build.ps1 -Phase Package -Archive "$PWD/Saved/Spike140" -Tag DeskPackage
./Simulate/Build.ps1
./Tests/Simulate/Run.ps1 -Phase view
./Tests/Simulate/Run.ps1 -Phase pair -Seed 91932
./Tests/Simulate/Run.ps1 -Phase pair -Seed 91638
./Tests/Simulate/Run.ps1 -Phase stress
```

The native runner serialises LumenCore calls. A visit passes a single-use memory mapping containing the current context, observer history, life watch and admission rows. On return the dashboard advances a disposable copy over just the visited interval. It compares the underlying context, history and watch byte for byte before accepting the result. It never promotes a rewind cursor or an unrelated run.

The view check renders the actual embedded layout and tests pacing. The pair check opens two offscreen Shipping visits and verifies 159 ticks per visit. Each phase uses a disposable profile and checks cold restore, continued play, cancellation and a damaged newest checkpoint. The stress phase covers one simulated day.
