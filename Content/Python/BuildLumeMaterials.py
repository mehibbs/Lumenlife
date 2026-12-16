"""Create native UE material assets for the Lumenlife 4.0 graphics study.

Run once in an editor commandlet with -run=pythonscript -script=<this file>
-AllowCommandletRendering. The generated materials are asset dependencies of
the packaged game. The game itself does not execute Python. Running again
preserves existing assets, including material edits made by an artist.

References
https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialEditingLibrary
https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialExpressionCustom
https://dev.epicgames.com/documentation/en-us/unreal-engine/custom-material-expressions-in-unreal-engine
"""
import unreal as ue

LIB = ue.MaterialEditingLibrary
ASSETS = ue.EditorAssetLibrary
FOLDER = "/Game/Lumen"


class Surface:
    """Small material graph builder. All expressions have editable, labelled inputs."""

    def __init__(self, material):
        self.material = material
        self.sources = {}
        self.input_row = 0
        self.output_row = 0

    def node(self, kind, x, y, **properties):
        expr = LIB.create_material_expression(
            self.material, getattr(ue, "MaterialExpression" + kind), x, y)
        if expr is None:
            raise RuntimeError("Unreal could not create MaterialExpression" + kind)
        for field, value in properties.items():
            expr.set_editor_property(field, value)
        return expr

    def source(self, name):
        if name == "Coverage":
            return self.source("Dye")[0], "A"
        if name not in self.sources:
            kind, properties = {
                "Dye": ("VertexColor", {}),
                "Rim": ("Fresnel", dict(exponent=2.15, base_reflect_fraction=0.0)),
                "SurfaceUV": ("TextureCoordinate", {}),
                "TissueUV": ("TextureCoordinate", dict(coordinate_index=1)),
                "Site": ("WorldPosition", {}),
                "ViewRay": ("CameraVectorWS", {}),
                "SunDirection": ("VectorParameter", dict(parameter_name=ue.Name("SunDirection"),
                                                       default_value=ue.LinearColor(.94, .29, .14, 1.))),
                "Viewport": ("ScreenPosition", {}),
                "Squall": ("ScalarParameter", dict(parameter_name=ue.Name("Squall"), default_value=0.0)),
                "Corona": ("ScalarParameter", dict(parameter_name=ue.Name("Corona"), default_value=0.0)),
                "SkyPower": ("ScalarParameter", dict(parameter_name=ue.Name("SkyPower"), default_value=1.0)),
                "BedCentre": ("ObjectPositionWS", {}),
                "SimSeconds": ("ScalarParameter", dict(
                    parameter_name=ue.Name("LumeTime"), default_value=0.0,
                    desc="Seconds on the world clock")),
            }[name]
            n = self.node(kind, -1060, self.input_row * 220 - 180, **properties)
            self.input_row += 1
            self.sources[name] = (n, "")
        return self.sources[name]

    def wire(self, expr, prop):
        field = getattr(ue.MaterialProperty, "MP_" + prop)
        if not LIB.connect_material_property(expr, "", field):
            raise RuntimeError("Material output unavailable: " + prop)

    def value(self, prop, number):
        n = self.node("Constant", -375, self.output_row * 260 - 180, r=float(number))
        self.output_row += 1
        self.wire(n, prop)

    def shader(self, prop, label, names, code):
        vector = prop in ("BASE_COLOR", "EMISSIVE_COLOR", "NORMAL", "WORLD_POSITION_OFFSET")
        kind = ue.CustomMaterialOutputType
        inputs = []
        for name in names:
            port = ue.CustomInput()
            port.set_editor_property("input_name", ue.Name(name))
            inputs.append(port)
        custom = self.node(
            "Custom", -535, self.output_row * 260 - 180, desc=label,
            code=code.strip(), inputs=inputs,
            output_type=kind.CMOT_FLOAT3 if vector else kind.CMOT_FLOAT1)
        self.output_row += 1
        for name in names:
            n, pin = self.source(name)
            if LIB.connect_material_expressions(n, pin, custom, name):
                continue
            # Some editor versions expose the vertex alpha output as Alpha.
            if name == "Coverage" and LIB.connect_material_expressions(n, "Alpha", custom, name):
                continue
            raise RuntimeError("Cannot connect %s to %s" % (name, label))
        self.wire(custom, prop)


def skin(m):
    # A fully depth-writing shell with colour at grazing angles, broad reflected
    # light and faint mineral seams. Translucent outer fins use their own pass.
    m.shader("BASE_COLOR", "Pearl mantle", ("Dye", "SurfaceUV", "Rim"), """
        float2 p = SurfaceUV.xy * 6.2831853;
        float fold = cos(14.0*p.y + 2.6*sin(3.0*p.x) + 1.3*sin(p.y*4.0+p.x));
        float stria = sin(23.0*p.x-5.0*p.y+fold*2.4);
        // Ray tracing hit shaders have no screen-space derivatives.
        float resolve = 0.;
        #if defined(PIXELSHADER) && PIXELSHADER
            resolve = 1.0-smoothstep(.035,.19,length(fwidth(p)));
        #endif
        float3 pearl = lerp(Dye.rgb, sqrt(saturate(Dye.rgb)), .24 + .31*Rim);
        return saturate(pearl*(.89+.055*resolve*(fold+stria)) + .028*Rim);
    """)
    m.shader("ROUGHNESS", "Mantle sheen", ("SurfaceUV",), """
        float2 st = SurfaceUV.xy;
        return .255 + .034*cos(39.0*st.y+3.1*sin(18.0*st.x));
    """)
    m.value("SPECULAR", .49)
    m.shader("EMISSIVE_COLOR", "Refracted edge", ("Dye", "Rim", "SurfaceUV"), """
        float d = Rim*7.1 + 1.3*sin(SurfaceUV.y*15.7);
        float3 film = .65 + .35*cos(float3(1.0,1.165,1.38)*d + float3(.4,.83,1.5));
        return Dye.rgb*(.115+.28*Rim) + film*Rim*(.14+.53*Rim);
    """)


def eye(m):
    m.shader("BASE_COLOR", "Iris pigment", ("Dye",), "return saturate(Dye.rgb);")
    m.value("ROUGHNESS", .098)
    m.value("SPECULAR", .59)
    m.shader("EMISSIVE_COLOR", "Corneal glancing light", ("Rim", "Dye"), """
        return .135*Dye.rgb + float3(.034,.078,.127)*Rim;
    """)


def glass(m):
    # The procedural fins carry the animal's own signal through their combs.
    # Estimate the spectral shift of a thin film with three optical paths.
    m.shader("EMISSIVE_COLOR", "Membrane interference", ("Dye", "SurfaceUV", "Rim"), """
        float2 p = SurfaceUV.xy;
        float a = 6.2831853*p.x;
        float h = p.y + .044*sin(a*3.+p.y*3.7) + .013*cos(7.*a-8.*p.y);
        float thickness = 5.6 + .77*sin(12.0*h) + .29*sin(4.*a-h*7.0);
        float phase = thickness*(1.48-.55*Rim);
        float3 fringe = .54+.46*cos(phase*float3(1.53,1.84,2.19)+float3(.25,.38,.6));
        float ribs = pow(saturate(.5+.5*cos(118.*h+1.7*sin(5.*a))),12.);
        // Microscopic inclusions sit on the curved shell and turn with it.
        float2 cell = p*float2(103.,49.) + float2(.37*sin(39.*h+5.*a), .32*cos(7.*a-h*54.));
        float2 id=floor(cell);
        id.x=fmod(id.x+103.,103.);
        float3 z=frac(id.xyx*float3(.1031,.11369,.13787));
        z+=dot(z,z.yzx+19.19);
        float2 offset=frac((z.xx+z.yz)*z.zy);
        float2 d=frac(cell)-.15-.70*offset;
        float nacre=pow(saturate(1.-dot(d,d)*16.),2.)*smoothstep(.72,.97,offset.y);
        #if defined(PIXELSHADER) && PIXELSHADER
            nacre*=1.-smoothstep(.22,.85,length(fwidth(cell)));
        #else
            nacre=0.;
        #endif
        #if defined(PIXELSHADER) && PIXELSHADER
            ribs *= 1.0-smoothstep(.012,.04,fwidth(h));
        #else
            ribs *= .18;
        #endif
        return Dye.rgb*(.52+.145*ribs)+(.072+.44*Rim+.075*ribs)*fringe
             + float3(.40,.79,.97)*Rim*Rim + nacre*float3(.73,1.07,1.15);
    """)
    m.shader("OPACITY", "Film density", ("Rim", "Coverage"), """
        return saturate(Coverage)*(.55+.36*Rim);
    """)


def glow(m):
    m.shader("EMISSIVE_COLOR", "Living phosphor", ("Dye",), "return 3.15*Dye.rgb;")
    m.shader("OPACITY", "Signal strength", ("Coverage",), "return saturate(Coverage);")


def stone(m):
    # Each octave yields a value and its analytic slope. Orient octaves in
    # different directions so the glancing sunlight never picks out a grid.
    # Keep the coordinates relative to the moving seabed as the tide recedes.
    def field(token, position):
        return """
        float3 RESULT;
        {
            float2 q = POINT;
            float2 i = floor(q);
            float2 f = frac(q);
            float2 w = f*f*(3.-2.*f);
            float4 x = frac((i.x + float4(0.,1.,0.,1.)) * .1031);
            float4 y = frac((i.y + float4(0.,0.,1.,1.)) * .11369);
            float4 z = x*(y+33.33)+y*(x+17.77);
            float4 v = frac((x+z)*(y+z));
            float2 slope = v.yz-v.xx + w.yx*(v.x-v.y-v.z+v.w);
            RESULT = float3(lerp(lerp(v.x,v.y,w.x),lerp(v.z,v.w,w.x),w.y),
                            slope*6.*f*(1.-f));
        }
        """.replace("RESULT", token).replace("POINT", position)

    terrain = """
        float strata = Site.z-BedCentre.z;
        float2 p = Site.xy + float2(.23,-.72)*strata;
        float footprint = 15.;
        #if defined(PIXELSHADER) && PIXELSHADER
            footprint = length(fwidth(p));
        #endif
        float closeUp = 1.-smoothstep(1.,6.,footprint);
        float middle = 1.-smoothstep(6.,34.,footprint);
        float2 r = float2(.8*p.x-.6*p.y,.6*p.x+.8*p.y);
    """ + field("bed", "r*.0097") + field("seam", "float2(p.y,p.x)*.052 + 1.2*bed.x") + field(
        "pore", "float2(.48*p.y+.88*p.x,.88*p.y-.48*p.x)*.34 + .84*seam.x")

    m.shader("BASE_COLOR", "Deposited layers", ("Site", "BedCentre", "Dye", "Coverage"), terrain + """
        float contour = abs(frac(strata*.013 + .42*bed.x + .07*seam.x) - .5);
        float vein = (1.-smoothstep(.01,.063,contour))*middle;
        float lichens = smoothstep(.41,.83,bed.x + .35*(seam.x-.5)*middle);
        float textureValue = .81 + .37*bed.x + .54*(seam.x-.5)*middle
                           + .66*(pore.x-.5)*closeUp;
        float3 stone = lerp(Dye.rgb, float3(.116,.275,.212),
                            lichens*smoothstep(.26,.65,Coverage)*.68);
        float wetLine = 1.-smoothstep(5.,52.,Site.z + 20.*(seam.x-.5));
        float3 flecks = float3(.125,.10,.071)*vein*seam.x;
        return saturate((stone*textureValue + flecks)*lerp(1.08,.76,wetLine));
    """)
    m.shader("NORMAL", "Weathering", ("Site", "BedCentre"), terrain + """
        float2 grain = float2(.8*bed.y+.6*bed.z,.8*bed.z-.6*bed.y);
        float2 n = .088*grain*(1.-smoothstep(20.,116.,footprint));
        n += .136*seam.zy*middle;
        n += .112*float2(.88*pore.y-.48*pore.z,.48*pore.y+.88*pore.z)*closeUp;
        return normalize(float3(-n,1.));
    """)
    m.shader("ROUGHNESS", "Tide pools", ("Coverage", "Site", "BedCentre"), terrain + """
        float wet = 1.-smoothstep(4.,55.,Site.z + 22.*(seam.x-.5));
        float stone = .82-.20*Coverage-.079*bed.x+.094*(seam.x-.5)*middle;
        return lerp(stone,.288+.11*bed.x,wet);
    """)
    m.shader("EMISSIVE_COLOR", "Mineral scatter", ("Coverage", "Site", "BedCentre", "Dye"), terrain + """
        float lowland = smoothstep(.14,.25,Coverage);
        float lichen = smoothstep(.29,.64,Coverage)*smoothstep(.42,.87,bed.x + .17*seam.x);
        float dust = smoothstep(.73,.97,pore.x)*closeUp;
        return Dye.rgb*(.038 + lowland*(.027+.058*bed.x))
             + float3(.014,.081,.091)*lichen*(.26 + .56*seam.x + 1.5*dust);
    """)
    m.value("SPECULAR", .33)


def water(m):
    # The signed depth in centimetres comes from the displaced surface UV.
    # It includes the actual swell and swimmer wakes. All the smaller waves
    # run on simulation time so a pause or rewind holds the whitewater too.
    m.shader("BASE_COLOR", "Bed seen through water", ("Dye", "Rim", "SurfaceUV"), """
        float shelf = 1.-smoothstep(3.,112.,SurfaceUV.x);
        float3 body = Dye.rgb*float3(.78,.90,1.03);
        return saturate((body + float3(.07,.099,.065)*shelf)*(1.-.56*Rim));
    """)
    m.shader("NORMAL", "Crossing wave trains", ("Site", "SimSeconds", "SurfaceUV"), """
        float2 p = Site.xy;
        float t = SimSeconds;
        float footprint = 13.;
        #if defined(PIXELSHADER) && PIXELSHADER
            footprint = length(fwidth(p));
        #endif
        // Refraction changes the local direction and amplitude of each train.
        float3 wind = sin(p.x*float3(.0053,-.013,.0084)
                         +p.y*float3(.0072,.0047,-.016)
                         +t*float3(-.86,.91,.54));
        float2 drift = float2(wind.x + .65*wind.z,wind.y - .53*wind.x);
        float2 q = p + 19.*drift;
        float4 dx = float4(.021,-.067,.079,.124);
        float4 dy = float4(.052,.036,.088,-.067);
        float4 phase = q.x*dx + q.y*dy + t*float4(-2.64,-3.17,-4.31,4.89);
        float4 swell = cos(phase);
        float4 local = float4(1.+.41*wind.y,1.-.39*wind.z,1.-.43*wind.x,1.+.36*wind.z);
        float4 blur = saturate(1.-footprint*float4(.014,.020,.032,.044));
        float4 sw = swell*float4(.52,.27,.13,.099)*blur*local;
        float2 n = -float2(dot(dx,sw),dot(dy,sw));
        float2 cap = p + 6.*drift + 4.*swell.xy;
        float4 ripple = cap.x*float4(.084,.216,-.36,.54)
                      + cap.y*float4(.19,-.165,.17,.118)
                      + t*float4(-5.7,6.8,-7.34,9.21);
        float4 tiny = cos(ripple + swell.zwxy)*saturate(1.-footprint*float4(.056,.091,.14,.22));
        n += float2(dot(tiny,float4(.007,.015,-.011,.008)),
                    dot(tiny,float4(.016,-.011,.005,.002)));
        n *= lerp(.69,1.,smoothstep(0.,52.,SurfaceUV.x));
        return normalize(float3(n,1.));
    """)
    m.shader("ROUGHNESS", "Wave variance", ("Site", "SurfaceUV"), """
        float d=12.;
        #if defined(PIXELSHADER) && PIXELSHADER
            d=length(fwidth(Site.xy));
        #endif
        float foam = 1.-smoothstep(6.,41.,SurfaceUV.x);
        return .157+.114*smoothstep(.5,21.,d)+.138*foam;
    """)
    m.value("SPECULAR", .235)
    m.shader("EMISSIVE_COLOR", "Phosphorescent wash", ("Dye", "Rim", "Site", "SurfaceUV", "SimSeconds"), """
        float2 p = Site.xy;
        float t = SimSeconds;
        float d = max(0.,SurfaceUV.x);
        float footprint = 30.;
        #if defined(PIXELSHADER) && PIXELSHADER
            footprint = length(fwidth(p));
        #endif
        float2 wave = sin(p.x*float2(.012,.0083)+p.y*float2(-.0054,.017)+t*float2(.79,-.82));
        float2 u = p + 34.*wave;
        float3 wash = sin(u.x*float3(.018,-.023,.044)+u.y*float3(.023,.016,-.021)
                         +t*float3(-1.49,1.36,1.12));
        float3 fine = sin(p.x*float3(.098,-.074,.162)+p.y*float3(-.054,.147,.066)
                          +1.34*wash.zxy+t*float3(-2.58,1.97,-2.19));
        float resolve = 1.-smoothstep(3.,14.,footprint);
        float breaker = .5 + dot(wash,float3(.19,.15,.16));
        float eddy = .5+dot(fine,float3(.20,.17,.13))*resolve;
        float travel = .5+.5*sin(1.92*t + .74*wave.y + .48*wash.x);
        float edge = d - (3.+travel*14.)*(.23+breaker) - 12.*(eddy-.5);
        float sheet = 1.-smoothstep(-4.,12.,edge);
        float lace = (1.-smoothstep(0.,7.+.23*footprint,abs(edge)))*resolve;
        float foam = sheet*(.16+.47*eddy) + lace*(.25+.29*breaker);
        float shelf = 1.-smoothstep(0.,154.,d);
        float branch = abs(.68*wash.x+.51*wash.y+.39*wash.z+.24*(eddy-.5));
        float caustic = (1.-smoothstep(.018,.163,branch))*resolve*shelf;
        float3 deep = float3(.007,.023,.057)+Dye.rgb*(.063+.046*breaker);
        float3 glow = float3(.022,.142,.137)*shelf*(.51+.40*breaker+.46*caustic);
        float3 froth = lerp(float3(.046,.33,.36),float3(.61,.91,.82),eddy);
        return (deep+glow)*(1.-.6*Rim) + froth*foam*(.46+.76*breaker);
    """)


def bloom(m):
    m.shader("BASE_COLOR", "Leaf tissue", ("Dye",), "return saturate(Dye.rgb);")
    m.shader("EMISSIVE_COLOR", "Light through leaves", ("Dye", "Rim"), """
        return Dye.rgb*(.19+.45*Rim);
    """)
    m.value("ROUGHNESS", .49)
    m.value("SPECULAR", .29)


def planet(m):
    m.shader("EMISSIVE_COLOR", "Banding and atmospheric limb", ("Dye", "SurfaceUV", "Rim"), """
        float y=SurfaceUV.y+.003*sin(18.0*SurfaceUV.x+4.3*SurfaceUV.y);
        float band=.96+.04*sin(y*75.)+.026*sin(y*138.+1.07*sin(32.*y));
        return Dye.rgb*band + Rim*Rim*float3(.075,.176,.38);
    """)


# Key, shading model, blend mode, graph function. All meshes are viewed from
# both sides as fins twist, pads fold and layers of kelp pass the camera.
PRESETS = (
    ("Skin",   "MSM_DEFAULT_LIT", "BLEND_OPAQUE",      skin),
    ("Eye",    "MSM_DEFAULT_LIT", "BLEND_OPAQUE",      eye),
    ("Glass",  "MSM_UNLIT",       "BLEND_TRANSLUCENT", glass),
    ("Glow",   "MSM_UNLIT",       "BLEND_ADDITIVE",    glow),
    ("Stone",  "MSM_DEFAULT_LIT", "BLEND_OPAQUE",      stone),
    ("Water",  "MSM_DEFAULT_LIT", "BLEND_OPAQUE",      water),
    ("Bloom",  "MSM_DEFAULT_LIT", "BLEND_OPAQUE",      bloom),
    ("Planet", "MSM_UNLIT",       "BLEND_OPAQUE",      planet),
)


def build(presets=PRESETS, folder=FOLDER):
    tools = ue.AssetToolsHelpers.get_asset_tools()
    if not ASSETS.does_directory_exist(folder):
        ASSETS.make_directory(folder)
    made = 0
    for key, shade, blend, build_graph in presets:
        name = "M_" + key
        path = folder + "/" + name
        if ASSETS.does_asset_exist(path):
            existing = ASSETS.load_asset(path)
            if not isinstance(existing, ue.MaterialInterface):
                raise RuntimeError("Unrelated asset already exists at " + path)
            ue.log("Preserved " + path)
            continue
        material = tools.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
        if not material:
            raise RuntimeError("Unable to create " + path)
        material.set_editor_property("two_sided", True)
        material.set_editor_property("blend_mode", getattr(ue.BlendMode, blend))
        # Single Layer Water validates its custom output on every graph edit.
        # Wire the full volume before enabling that model.
        if shade != "MSM_SINGLE_LAYER_WATER":
            material.set_editor_property("shading_model", getattr(ue.MaterialShadingModel, shade))
        build_graph(Surface(material))
        if shade == "MSM_SINGLE_LAYER_WATER":
            material.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
        # 5.8 returns an array of compiler diagnostics. Some preceding versions
        # return None on success. Fail an unattended build on reported errors.
        problems = LIB.recompile_material(material)
        if problems:
            raise RuntimeError(path + " shader compiler errors: " + str(list(problems)))
        if not ASSETS.save_loaded_asset(material, False):
            raise RuntimeError("Failed to save " + path)
        made += 1
        ue.log("Saved " + path)
    ue.log("LUMEN_MATERIALS_OK %d built, %d retained" % (made, len(presets) - made))


if __name__ == "__main__":
    build()
