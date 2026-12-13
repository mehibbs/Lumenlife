# Choose the game resolution

Press **Esc** during play to pause and open **Settings**. If a panel or film is open, Esc closes it first. Leave the menu with **Esc** to return to the same moment and speed. A paused sea stays paused.

1. Click the arrows beside **Resolution**, or use **Left** and **Right**. The desktop size fills the screen without a border. Smaller sizes open in a window.
2. Click **Preview** or press **Enter**. The game waits for the selected size before offering **Keep**.
3. Click **Keep** or press **Enter** again to use the resolution for every sea on this device. **Esc** or 15 seconds without confirmation restores the previous size.

The choice is saved immediately in your local game preferences. You can close the menu without saving a world. **S** saves the sea and returns to play. **Q** opens a separate quit confirmation. Press **Q** again to quit or **Esc** to go back.

The number of pixels in the window and the detail of the 3D scene are separate. Press **P** during play to keep full detail at 3× and 10×. **F1** shows the current render percentage.

## How the setting is stored

The game reads the confirmed width and height from the `Lumenlife.Display` section of `GameUserSettings.ini` at startup. A saved size that no longer fits the desktop is ignored. Explicit window and resolution launch flags take precedence for that run. For example, **Showcase.cmd** keeps its requested window size. Neither launching a showcase nor cancelling a preview replaces the confirmed preference.

[SettingsMenu.cpp](../Source/Lumenlife/SettingsMenu.cpp) handles input and resizing. [SettingsSheet.inl](../Source/Lumenlife/SettingsSheet.inl) draws the paused menu and its mouse targets. The resolution controls have their own state within the menu. Other preferences can share the same modal input, pause and return behaviour.

## Check the display controls

After compiling the editor target, run `./Scripts/VerifyDisplay.ps1 -Editor`. For an existing Windows package, run `./Scripts/VerifyDisplay.ps1 -Windows <package-folder>`.

The check creates a fresh profile under `Saved/Checks` and runs three game processes. It exercises panel navigation, mouse targets, a cancelled preview, an expired preview, confirmation, resuming a paused sea and an explicit launch override. The last process opens a different seed without size flags. It must use the confirmed resolution. The check also verifies screenshot dimensions, unchanged simulation checksums during menu use and the absence of world saves.
