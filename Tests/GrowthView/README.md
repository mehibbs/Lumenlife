# Front-hand rendering

Run `./Tests/GrowthView/Run.ps1` with MSVC and the Windows SDK. The fixture compiles the production shape constructor, leg, digit and unfolding code against a small geometry adapter. It records the centres submitted for the skin and limb primitives before tessellation. Scratch files stay in `Saved/GrowthView`.

The input is two adjacent native pictures plus the current `LLShoreBody` and `LLShoreGrip`. The fixture builds only the subject and its held reed in the frame. It freezes interpolation on a change of owner or identity. Completed positions must agree with the public native view. A free target turns and scales with the body between samples. A moving grip uses the rendered shaft's signed offset. Its completed contact already includes slip.

At detail 0 the two limb ends straddle the native point. At details 1 and 2 the fixture measures the middle digit for a free hand and the midpoint between opposing digits for a grip. Their paired midpoint is the common XY target. The visual spacing of pads is decorative. It does not define the pickup radius.

## Capture references

Use Sea 71038 with rule 110. Coordinates are in native world units. Multiply by ten for centimetres.

| Subject | Tick | View | Body XY | Hand XY |
| --- | ---: | --- | --- | --- |
| #47 | 3,856 | Free before pickup | 491.917, 74.613 | 496.659, 57.967 |
| #47 | 3,857 | First hold on reed 157 | 492.083, 73.953 | 498.254, 54.195 |
| #47 | 3,875 | Mid-carry | 499.369, 62.563 | 510.905, 50.110 |
| #47 | 3,893 | Last held frame | 509.514, 53.086 | 522.751, 42.219 |
| #47 | 3,894 | Released | 510.140, 52.585 | 523.561, 41.628 |
| #52 | 4,133 | Birth | 748.784, 26.000 | 740.054, 20.109 |
| #52 | 4,699 | Free after missing reed 111 | 794.492, 118.155 | 808.739, 127.004 |

A focused actor always receives detail 2. To see the simplest silhouette, keep the actor in the camera cone, focus elsewhere and pull back beyond 76 body radii. Inspect above and from the side, especially at the pickup, end of the hold and young hand. The fixture cannot check camera occlusion, materials, shading, GPU submission or the actual clock-to-frame wiring.
