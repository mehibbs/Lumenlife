"""Explore materials. Distances are centimetres. Every phase uses viewed time."""

from BuildLumeOptics import field
from LivingSea import caustics, stone, volume_output
from LivingTissue import glass, _normal
from GraphicsStudy import foam


# A pulse has its own colour, so keep reflected light on the outside of the
# adult bell. Use the existing growth folds instead of a new identifying stripe.
film = """
    float latitude = (st.y-.5)*3.14159265;
    float crown = sin(latitude);
    float fore = cos(angle)*cos(latitude);
    float shoulder = smoothstep(.07,.53,crown)*(1.-smoothstep(.32,.82,fore));
    float3 tint = lerp(float3(.41,.49,.65),float3(.94,.98,1.),smoothstep(-.37,.94,crown));
    float3 colour = veil*tint;
    float3 opal = lerp(float3(.21,.75,.93),float3(1.,.64,.35),spectral.x);
    float lip = exp2(-17.*abs(reflected.z-.17));
    float reflection = smoothstep(.27,.89,reflected.z);
    float flecks = visible*pearl*pearl*smoothstep(.36,.94,bead.y);
    colour += shoulder*(.22*filament+.065*crease)*opal + flecks*opal*.59;
    colour += float3(.26,.63,.93)*(.23*lip+.66*Rim*Rim+.26*reflection);
    colour += float3(.96,.83,.63)*.27*pow(saturate(reflected.z),14.);
    veil = lerp(veil,colour,adult);
"""


def eye(m):
    _normal(m)
    m.shader("BASE_COLOR", "Iris beneath the wet cornea", ("Dye",),
             "return saturate(Dye.rgb*float3(1.12,1.15,1.07));")
    m.value("ROUGHNESS", .105)
    m.value("SPECULAR", .55)
    m.shader("EMISSIVE_COLOR", "Reflected sky and lower iris",
             ("Dye", "FilmNormal", "ViewRay", "Rim"), """
        float3 r = reflect(-ViewRay,FilmNormal);
        float sky = smoothstep(.17,.88,r.z);
        float arc = exp2(-29.*abs(r.z-.38));
        float iris = saturate(3.*max(Dye.g,Dye.r));
        float3 pigment = Dye.rgb*(.22+.49*iris*(1.-sky));
        float catchLight = pow(saturate(dot(r,normalize(float3(-.38,-.47,.80)))),76.);
        return pigment + float3(.081,.194,.286)*(.74*sky+.41*arc+.39*Rim)
               + float3(.73,.94,1.)*catchLight;
    """)


# Work in shelf coordinates for all the fine detail. Site.z by itself tracks
# wetness as the bed moves. Never re-colour the background mountain range.
patina = """
    float vein = (1.-smoothstep(.012,.091,abs(frac(.37*sheet+.094*fault)-.5)))*midMask;
    float pore = smoothstep(.54,.81,pores*.71+grit*.29)*nearMask;
    float pool = smoothstep(.23,.82,bed+.32*layer);
    float3 slate = mineral*float3(.51,.88,1.14)+float3(.009,.018,.028);
    float3 clay = mineral*float3(1.02,.93,.72);
    float3 face = lerp(slate,clay,smoothstep(.25,.83,fault+.14*layer));
    float moss = smoothstep(.32,.58,Coverage)*smoothstep(.27,.62,1.-pool+.28*layer);
    float3 velvet = lerp(float3(.012,.059,.067),float3(.105,.324,.133),saturate(.36+layer+.41*pool));
    face = lerp(face,velvet,moss*.79);
    face *= 1.-.39*pore-.23*vein;
    face += float3(.060,.052,.031)*mark*(.17+pool)*(1.-moss);
    float wetEdge = 1.-smoothstep(4.,95.,Site.z+trail);
    face *= lerp(1.,float3(.43,.69,.88),wetEdge);
    mineral = lerp(mineral,face,1.-mountains);
"""


def leaves(m):
    m.shader("BASE_COLOR", "Creased leaves and translucent margins", ("SurfaceUV", "Dye", "Rim"), """
        float2 uv = SurfaceUV.xy;
        float x = abs(uv.x-.5)*2.;
        float rib = exp2(-28.*x);
        float edge = smoothstep(.77,1.,x);
        float veins = .5+.5*cos(51.*uv.y-8.*x-3.*x*x);
        float3 leaf = Dye.rgb*(.57+.71*uv.y+.19*veins+.35*Rim);
        return saturate(leaf + float3(.16,.18,.057)*rib*uv.y + edge*leaf*.57);
    """)
    m.shader("EMISSIVE_COLOR", "Backlit lamina", ("Dye", "Rim", "SurfaceUV"), """
        return Dye.rgb*(.075+.16*SurfaceUV.y+.39*Rim);
    """)
    m.value("ROUGHNESS", .406)
    m.value("SPECULAR", .36)


# Resolve capillary waves only where their wavelengths cover several pixels.
# At distance the broad swells turn slowly with the current. Warping their
# phase keeps the oblique reflection from resolving into a regular grid.
wave_normal = field + """
    float2 p = Site.xy;
    float t = SimSeconds;
    float pix = 50.;
    #if defined(PIXELSHADER) && PIXELSHADER
        pix = max(.01,length(fwidth(p)));
    #endif
    float2 drift = float2(.071,-.053)*t;
    float2 eddy = float2(w.n(.0026*p+drift),w.n(.0017*p.yx-drift));
    float2 q = p+145.*eddy;
    float3 broad = sin(q.x*float3(.0048,.0097,-.0033)+q.y*float3(.007,-.005,.0114)
                     +float3(-.87,.53,.76)*t);
    float2 slope = .032*float2(broad.x+.57*broad.z,broad.y+.66*broad.x);
    q += 19.*broad.xy+7.*broad.zz;
    float4 dx = float4(.019,-.046,.052,.117);
    float4 dy = float4(.031,.023,.082,-.053);
    float4 trains = cos(dx*q.x+dy*q.y+float4(-1.4,-2.13,-2.97,-3.7)*t);
    float4 energy = trains*float4(1.04,.65,.24,.12)*saturate(1.-pix*float4(.009,.018,.029,.041));
    slope += float2(dot(dx,energy),dot(dy,energy));
    float2 detail = .12*p+1.6*trains.zw+.47*trains.xy;
    slope += .029*sin(detail+sin(detail.yx*.71+t*2.)+float2(-5.8,4.7)*t)*saturate(1.-pix*.094);
    float breeze = (.74+.62*eddy.y+1.07*Squall+.54*SurfaceUV.y);
    slope *= breeze*lerp(.41,1.,smoothstep(0.,58.,SurfaceUV.x))*(1.-smoothstep(26.,170.,pix));
    return normalize(float3(-slope,1.));
"""


def water(m):
    from LivingSea import wash
    inputs = ("Site", "SurfaceUV", "SimSeconds", "Squall")
    surf = wash + foam
    m.shader("NORMAL", "Bent swell and wind ripples", inputs, wave_normal)
    m.shader("ROUGHNESS", "Rough foam and filtered distance", inputs, surf + """
        return .15+.196*smoothstep(5.,34.,pixel)+.34*foam+.027*Squall;
    """)
    m.value("SPECULAR", .32)
    m.shader("BASE_COLOR", "Depth and plankton", inputs+("Dye", "Rim"), surf + """
        float3 hue = lerp(Dye.rgb*float3(.29,.58,.74),float3(.055,.34,.246),shallows*.41);
        return saturate(lerp(hue*(1.-.59*Rim),float3(.62,.84,.80),foam));
    """)
    m.shader("OPACITY", "Clear pools and broken foam", inputs, surf + """
        return saturate(.52-.38*shallows+.92*foam+.12*wakes);
    """)
    _normal(m)
    m.shader("EMISSIVE_COLOR", "Refracted shallows and a path to the sun",
             inputs+("Dye", "SkyPower", "Rim", "FilmNormal", "ViewRay", "SunDirection"), surf + """
        float day = SkyPower*(1.-.71*Squall);
        float3 r = reflect(-ViewRay,FilmNormal);
        float3 sun = normalize(SunDirection.xyz);
        float2 path = (r.xy-sun.xy);
        float lateral = dot(path,float2(sun.y,-sun.x));
        float error = r.z-sun.z;
        float along = saturate(dot(r.xy,sun.xy)*2.);
        float glitter = exp2(-86.*lateral*lateral-14.*error*error)*along;
        float sparkle = exp2(-405.*lateral*lateral-72.*error*error)*along;
        float3 reflected = lerp(float3(.008,.024,.073),float3(.052,.19,.298),day);
        reflected *= .44+.56*smoothstep(-.28,.41,r.z);
        reflected += float3(1.,.55,.233)*(glitter*.69+sparkle*3.6)*SkyPower*(1.-.52*Squall);
        float2 q = wind*1.26+wav*.71;
        float focus = abs(sin(q.x-.67*wav.y)+.91*sin(q.y)+.61*sin(1.72*q.x+q.y));
        float shafts = exp2(-10.*focus)*resolved;
        float3 pool = float3(.027,.18,.146)*shallows*(.41+.32*breaking+1.02*shafts);
        float3 sea = Dye.rgb*float3(.094,.21,.31)+float3(.003,.012,.028);
        float3 light = (sea+pool)*(.68+.55*day)*(1.-.6*Rim)+reflected*Rim;
        return light + float3(.34,.56,.54)*foam*(.34+.66*SkyPower)*(.49+.62*breaking);
    """)
    volume_output(m)


def kelp(m):
    # The root stays on the deep sheet. Phase is continuous across a blade,
    # so the frilled edge and its central spine share the same motion.
    m.shader("WORLD_POSITION_OFFSET", "Current across the kelp bed",
             ("Site", "SurfaceUV", "SimSeconds"), """
        float h = SurfaceUV.y;
        float phase = dot(Site.xy,float2(.0031,-.0024))-.71*SimSeconds;
        float swell = sin(phase-2.7*h)+.36*cos(1.72*phase+4.5*h);
        return float3(36.*swell,19.*cos(phase-2.*h),-5.*abs(swell))*h*h;
    """)
    m.shader("EMISSIVE_COLOR", "Deep water and filtered sunlight",
             ("Site", "SurfaceUV", "Dye", "Rim", "SimSeconds"), caustics + """
        float h = SurfaceUV.y;
        float edge = abs(2.*SurfaceUV.x-1.);
        float ribs = .5+.5*cos(84.*h-5.*edge);
        float vein = exp2(-27.*edge)+.46*smoothstep(.82,.99,edge);
        float3 pigment = Dye.rgb*(.09+.31*h+.08*ribs+.19*vein+.65*sunlight);
        return pigment + float3(.01,.078,.107)*(.48+Rim)*(.27+.73*h);
    """)
    m.shader("OPACITY", "Dissolve on the ascent", ("SurfaceUV", "SimSeconds", "Coverage"), """
        float h = SurfaceUV.y;
        return Coverage*smoothstep(.0,.23,h)*(1.-smoothstep(139.,166.,SimSeconds));
    """)


PRESETS = (
    ("Kelp14", "MSM_UNLIT", "BLEND_TRANSLUCENT", kelp),
    ("Glass14", "MSM_UNLIT", "BLEND_TRANSLUCENT", lambda m: glass(m, film)),
    ("Eye14", "MSM_DEFAULT_LIT", "BLEND_OPAQUE", eye),
    ("Stone14", "MSM_DEFAULT_LIT", "BLEND_OPAQUE", lambda m: stone(m, patina)),
    ("Bloom14", "MSM_DEFAULT_LIT", "BLEND_OPAQUE", leaves),
    ("Water14", "MSM_SINGLE_LAYER_WATER", "BLEND_OPAQUE", water),
)
