"""Opt-in Explore study. Build with Light -Extra @('-LumeGraphicsStudy').

Use -CustomConfig=GraphicsStudy in the editor game to compare these three
packages with the originals. No world state or free-running material time.
"""

from BuildLumeMaterials import build
import LivingSea
import LivingTissue


# The latitude/longitude parameterisation is attached to the deformed bell.
# Work in anatomical coordinates so the stripe meets itself at the seam and
# tapers away from the eyes. Keep the original juvenile and fin treatments.
mantle = """
    float latitude = (st.y-.5)*3.14159265;
    float nose = cos(angle)*cos(latitude);
    float side = abs(sin(angle))*cos(latitude);
    float crown = sin(latitude);
    float shoulder = smoothstep(.23,.73,side)*(1.-smoothstep(.27,.67,nose));
    float arcHeight = crown-.39+.23*nose*nose;
    float scallop = 23.*nose-4.*arcHeight+1.3*sin(7.*nose);
    float edge = arcHeight+.063*cos(scallop);
    float aaWidth = .4;
    #if defined(PIXELSHADER) && PIXELSHADER
        aaWidth = max(.001,fwidth(edge));
    #endif
    float rib = (1.-smoothstep(.008,.019+aaWidth,abs(edge)))*min(1.,.021/aaWidth);
    float echo = (1.-smoothstep(.005,.013+aaWidth,abs(edge-.102)))*min(1.,.012/aaWidth);
    float recess = exp2(-13.*abs(edge-.039));
    float3 pearlHue = lerp(float3(.27,.88,.92),float3(1.,.71,.33),.5+.5*cos(6.*nose+4.*Rim));

    // A darker inner wall lets the changing body dye show through. The
    // angled reflection belongs to the outside, above the growth ridges.
    float3 film = veil*lerp(float3(.44,.53,.66),float3(.77,.81,.88),smoothstep(-.35,.82,crown));
    film *= 1.-.59*shoulder*recess;
    film += shoulder*pearlHue*(1.38*rib+.56*echo)*(.66+.34*thick);
    float horizon = exp2(-18.*abs(reflected.z-.19));
    float3 skyTint = lerp(float3(.14,.49,.57),float3(.59,.79,1.),sky);
    film += skyTint*(.31*horizon+.78*Rim*Rim+.20*sky*sky);
    veil = lerp(veil,film,adult);
"""


# Spend the existing noise samples on distinct retreating pools of foam
# instead of whitening the whole depth contour. Preserve the swimmer wake.
foam = """
    float broken = smoothstep(.21,.74,breaking+.14*wav.y);
    float lip = exp2(-.48*abs(swash-4.*wav.y));
    float fringe = band*(.024+.66*lace)*(.34+.66*broken);
    float washBack = exp2(-.21*abs(swash-13.+6.*wav.y))*broken*lace;
    foam = saturate(fringe + lip*(.08+.62*broken) + .68*washBack + wakes*(.27+.89*lace));
"""


# SkyPower, viewed time, signed water depth and surface normals are already
# available. Preserve the opaque path and its depth testing against feet.
water_light = """
    float light = SkyPower*(1.-.72*Squall);
    float shoal = shallows*(1.-foam);
    float channel = smoothstep(-.72,.76,wav.x-.41*wav.y);
    float3 sand = lerp(float3(.009,.063,.063),float3(.096,.31,.213),channel);
    bed = bed*.48 + sand*shoal*(.23+.77*light)*(.63+.54*breaking);
    bed += float3(.15,.29,.19)*shafts*shoal*light*channel;
    subsurface *= float3(.66,.79,1.12);
    float3 skyColour = lerp(float3(.012,.032,.084),float3(.17,.32,.51),light);
    fizz += skyColour*Rim*(1.-foam)*(.53+.47*channel);
"""


# The rock graph's folded strata are in the moving shelf's coordinates.
# Only the wet boundary uses absolute height. Exclude the distant skyline.
strata = """
    float split = abs(frac(sheet*.67+.13*bed+.018*layer)-.5);
    float width = .07;
    #if defined(PIXELSHADER) && PIXELSHADER
        width = clamp(fwidth(split),.002,.07);
    #endif
    float fissure = 1.-smoothstep(.002,.012+width,split);
    float rim = 1.-smoothstep(.003,.013+width,abs(split-.024));
    float grainWeight = midMask*(1.-mountains)*saturate(.72+layer)*min(1.,.024/width);
    float3 coolRock = mineral*float3(.69,.88,1.06);
    float3 warmRock = mineral*float3(1.08,.96,.79);
    float3 face = lerp(coolRock,warmRock,smoothstep(.10,.86,fault));
    face *= 1.-.67*fissure*grainWeight;
    face += float3(.124,.086,.047)*rim*grainWeight;
    float stain = 1.-smoothstep(3.,88.,Site.z+trail);
    face *= lerp(1.,float3(.48,.80,.97),stain);
    mineral = lerp(mineral,face,1.-mountains);
"""


def build_study(presets):
    graphs = {
        "Glass8": lambda m: LivingTissue.glass(m, mantle),
        "Water8": lambda m: LivingSea.surface(m, False, foam, water_light),
        "Stone8": lambda m: LivingSea.stone(m, strata),
    }
    study = [(name, shade, blend, graphs[name])
             for name, shade, blend, _ in presets if name in graphs]
    if len(study) != len(graphs):
        raise RuntimeError("Missing study material definition")
    build(study, folder="/Game/GraphicsStudy")
