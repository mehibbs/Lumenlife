# Earlier wild-sea studies

These studies used the 8.0 and 8.1 simulations. Several experiments follow the same animals and seas, so their samples overlap. The interventions run on copies. For the 9.0 results, see [recognition](Recognition.md) and the [paired ecological comparison](Data/9.0/Field/README.md).

| Question | Evidence |
| --- | --- |
| How much energy changes hands, and what does a newborn inherit? | [Pursuit and inheritance](Balance.md) |
| Does recognition change gifts? | [Partner comparisons](Bonds.md) |
| Can an observed turn pass through two lessons? | [Signals and imitation](Culture.md) |
| Do returning guests use the same structure? | [Shelter histories](Homes.md) and [Finn and Echo](Neighbours.md) |
| Do forecasts and orientation change feeding? | [Steering and feeding](Horizons.md) |

## Reproduce the historical runs

The tests instrument specific lines of the earlier simulation. Use the snapshot below with Git, PowerShell 7, Node.js and the [Windows C++ tools](Build.md). The snapshot contains the study scripts alongside the source they measured. Run these commands from the repository root with a fresh destination under Saved.

```powershell
New-Item -ItemType Directory -Force Saved | Out-Null
git archive --format=zip --output=Saved/Studies.zip 5cdd186 Bridge Tests Scripts Source Notes/Data
Expand-Archive Saved/Studies.zip Saved/Studies
Set-Location Saved/Studies
./Tests/Horizons/Run.ps1 -Phase Exchange
./Tests/Homes/Run.ps1 -Smoke -Workers 1
```

The first test replays four transfers. The second checks a single shelter history. Run the other commands in each study guide from the same extracted directory. The full studies take substantially longer.
