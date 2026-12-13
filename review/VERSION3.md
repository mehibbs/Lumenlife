# Lumenlife 3.0 rendering checks

The 3.0 live test uses Opal Deep, seed 306. The 2.1 replay in that edition used seed 91. Individual behaviour, composition and light have all changed. Compare branches of a renderer with a fixed engine and scene. Comparing different world seeds does not isolate any one effect.

The view from above uses a camera ray fan, precomputed water caustics, the real elevation texture and independent extinction lengths for scattered and transmitted light. [Akkaynak and Treibitz](https://openaccess.thecvf.com/content_CVPR_2019/html/Akkaynak_Sea-Thru_A_Method_for_Removing_Water_From_Underwater_Images_CVPR_2019_paper.html) motivated separating attenuation from backscatter. The game uses an artistic approximation in a fictional medium.

In the 3D camera, [AMD's depth of field design](https://gpuopen.com/manuals/fidelityfx_sdk/techniques/depth-of-field/) informed the depth-aware sample rejection and [Epic's bloom documentation](https://dev.epicgames.com/documentation/en-us/unreal-engine/bloom-in-unreal-engine) informed the three scales of light diffusion. Highlight compression preserves the ratios of the brightest channels before rolling off saturation, inspired by [Khronos' Neutral mapping](https://www.khronos.org/gltf/pbr/). The grade receives display-encoded custom material colours. This is an approximation to linear light. The intermediate 4× multisampled buffer uses RGBA16F where supported up to four megapixels, then 8-bit to control bandwidth. Output is SDR.

The water, atmosphere and organism modules have separate research and test notes. See atmosphere/COAST.md and organisms/README.md. See neural/README.md for controlled experiments, the gradient check, ablations and their limitations.

## Running again

Use Node with Playwright available and Chrome installed. From the root, run `node build.js`, `node review/loop.cjs graphics a`, `node review/loop.cjs performance a` and `node review/loop.cjs software a`. Use a fresh tag for each pass. The loop checks GL errors, image contrast, extreme highlight clipping and changes to simulation bytes. It measures rendering calls and browser timing, not end-to-end desktop display latency. The exported results under review/results use 1440 × 900 on the RTX 4070 Laptop GPU and forced software rendering. Recorded warm runs are short and exclude loading, shader compilation, most UI and simulation work. The 4K spot checks are correctness tests. No hardware frame rate is guaranteed. SwiftShader uses reduced detail.

Run `node mind-check.cjs` to open the 3.0 decision view at the actual crossing, test removing the previous memory state and verify the two clocks and snapshots. Run `node integrate.cjs` for a broader UI test including export and re-import.
