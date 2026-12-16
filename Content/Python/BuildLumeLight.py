"""Build Living Light's versioned graphs, preserving existing assets."""
import os
import sys
import unreal as ue

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from BuildLumeMaterials import build
import LivingSea as sea
import LivingTissue as tissue
import Discovery

PRESETS = (
    ("Skin8", "MSM_DEFAULT_LIT", "BLEND_OPAQUE", tissue.skin),
    ("Eye8", "MSM_DEFAULT_LIT", "BLEND_OPAQUE", tissue.eye),
    ("Glass8", "MSM_UNLIT", "BLEND_TRANSLUCENT", tissue.glass),
    ("Glow8", "MSM_UNLIT", "BLEND_ADDITIVE", tissue.glow),
    ("Stone8", "MSM_DEFAULT_LIT", "BLEND_OPAQUE", sea.stone),
    ("Water8", "MSM_DEFAULT_LIT", "BLEND_OPAQUE", sea.water),
    ("Bloom8", "MSM_DEFAULT_LIT", "BLEND_OPAQUE", sea.bloom),
    ("Current8", "MSM_UNLIT", "BLEND_TRANSLUCENT", sea.current),
    ("Stratus8", "MSM_UNLIT", "BLEND_TRANSLUCENT", sea.banks),
    ("Lagoon8", "MSM_SINGLE_LAYER_WATER", "BLEND_OPAQUE", sea.lagoon),
)

if __name__ == "__main__":
    flags = ue.SystemLibrary.get_command_line().lower().split()
    available = PRESETS + Discovery.PRESETS
    selected = [p for p in available if "-lumelight=" + p[0].lower() in flags]
    if not selected and any(flag.startswith("-lumelight=") for flag in flags):
        raise RuntimeError("Unknown Living Light material")
    if "-lumegraphicsstudy" in flags:
        from GraphicsStudy import build_study
        build_study(PRESETS)
    else:
        build(selected or available)
    ue.log("LUMEN_LIGHT_OK")
