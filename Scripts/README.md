# Building and checking the game

Run these commands in PowerShell 7 from the repository root after completing the [Windows setup](../Notes/Build.md#build-on-windows).

1. Run `./Scripts/BuildCore.ps1 -Test` for the [native build and tests](BuildCore.ps1) without Unreal.
2. For the game, run `./Scripts/Build.ps1 -Phase Compile` and then `./Scripts/Build.ps1 -Phase Package`. [Build.ps1](Build.ps1) archives the Windows game under `Saved/Package` by default.
3. Check the packaged [observation route](VerifyObservation.ps1) with `./Scripts/VerifyObservation.ps1 -Windows "$PWD/Saved/Package/Windows" -Route Observation`.

The last command launches the packaged game with an isolated profile and writes its evidence under `Saved/Checks`.
