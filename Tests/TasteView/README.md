# Live light and diet checks

Run `./Tests/TasteView/Run.ps1` with PowerShell 7, MSVC and the Windows SDK.
Each run writes a new directory under `Saved/TasteView`. With the rule
112 core, frame and growth helpers present, the run must print the
native mesh count, Bram's credit and four hand checks. A standalone
viewer checkout prints a fixture notice. Supply `-DependencyRoot` with
the integrated checkout to require the native checks in that case.

The optional `-ReferenceHabitat` argument accepts the archived v11.1
`Source/Lumenlife/LumeHabitat.cpp`. The check compares its food pass
with the current positions, normals, colours and triangle indices for
the older rules and for pearls.

## Staging the view

Use the rule 112 snapshot at the selected tick. Keep the same front-hand
projection as rule 110 via `LumeHasGrowth`. Inside the existing Inspect
block in `ALandfallHUD::DrawHUD`, with `Hero` from `F.Get(F.Focus)`, the
following places the card clear of the controls and right-hand sheet.

```cpp
const float TasteX=28*K;
const float TasteY=113*K;
const float TasteScale=1.f+.5f*A->ExplorerZoom;
#include "TasteDetail.inl"
```

The card checks the rule itself. At 1280 × 720 and 1920 × 1080, inspect
at 100% and 200%. Check the counts after a selection change and on
rewind. In Sea 71038, follow Bram #32 from tick 1001 to 1002. One
grain adds 10.0445967 energy, displayed as 10.045. Contacts include
zero returns. Pearls, remains and transfers stay separate.

## Evidence and limits

* `Patterns.png` draws a fleck on the left and grain on the right using
  the actual food triangles. The lower row uses luminance alone. Both
  patterns have the same footprint, nucleus motion and outer fade.
* The brightness check integrates linear luminance times opacity over
  each triangle, then repeats with byte-rounded vertex colours. It checks
  relative error against the earlier solitary light below 0.001% and 1%
  respectively. No new mesh, indices or particles are required.
* `FixtureDetail.png` uses constructed readings. `Live32.png` uses native
  input and the clock's projection. The limb checks compare both rendered
  tips at three detail levels against completed and intermediate poses.
* These CPU checks omit engine fonts, postprocessing, fog, tone mapping,
  hardware controls, GPU upload and delivery timing. Inspect the packaged
  sea for visibility in motion and at a distance.
